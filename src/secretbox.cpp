#include "secretbox.h"
//----------------------------------------------
#include <QByteArray>
#include <QCryptographicHash>
#include <QFile>
#include <QMessageAuthenticationCode>
#include <QSettings>
#include <QStringList>
#include <QtGlobal>
//----------------------------------------------
#ifdef Q_OS_WIN
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <dlfcn.h>
#endif

//----------------------------------------------

static const char kSealPrefix[] = "enc1:";

//----------------------------------------------

static QByteArray machineMaterial()
{
    static QByteArray cached;
    static bool ready = false;
    if (ready)
        return cached;
    ready = true;

    QStringList parts;

#ifdef Q_OS_WIN
    typedef DWORD (WINAPI *FirmwareFn)(DWORD, DWORD, PVOID, DWORD);
    HMODULE kernel = GetModuleHandleW(L"kernel32.dll");
    FirmwareFn firmware = 0;
    if (kernel)
        firmware = (FirmwareFn)GetProcAddress(kernel, "GetSystemFirmwareTable");
    if (firmware)
    {
        const DWORD provider = 0x52534D42; // 'RSMB'
        const DWORD bytes = firmware(provider, 0, 0, 0);
        if (bytes > 8 && bytes < 1024 * 1024)
        {
            QByteArray table(int(bytes), 0);
            if (firmware(provider, 0, table.data(), bytes) == bytes)
            {
                const unsigned char *data =
                    reinterpret_cast<const unsigned char *>(table.constData());
                const unsigned char *end = data + bytes;
                const unsigned char *cursor = data + 8;
                while (cursor + 4 <= end)
                {
                    const unsigned char type = cursor[0];
                    const unsigned char length = cursor[1];
                    if (length < 4 || cursor + length > end)
                        break;
                    if (type == 1 && length >= 25)
                    {
                        QByteArray uuid(reinterpret_cast<const char *>(cursor + 8), 16);
                        bool blank = true;
                        bool filled = true;
                        for (int i = 0; i < uuid.size(); ++i)
                        {
                            const unsigned char b = static_cast<unsigned char>(uuid.at(i));
                            if (b != 0)
                                blank = false;
                            if (b != 0xff)
                                filled = false;
                        }
                        if (!blank && !filled)
                            parts.append(QString::fromUtf8("uuid:") + QString::fromLatin1(uuid.toHex()));
                    }
                    const unsigned char *text = cursor + length;
                    while (text + 1 < end && !(text[0] == 0 && text[1] == 0))
                        ++text;
                    if (text + 1 >= end)
                        break;
                    cursor = text + 2;
                    if (type == 127)
                        break;
                }
            }
        }
    }

    // Read the 64-bit registry view explicitly: a 32-bit process is redirected
    // to WOW6432Node, where MachineGuid can be missing. Without this the 32-bit
    // and the 64-bit build derive different keys, so a key sealed by one is
    // unreadable by the other even on the same machine.
    QString guid;
    {
        const wchar_t *keyPath = L"SOFTWARE\\Microsoft\\Cryptography";
        HKEY key = 0;
        if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, keyPath, 0, KEY_READ | KEY_WOW64_64KEY, &key)
            != ERROR_SUCCESS)
        {
            RegOpenKeyExW(HKEY_LOCAL_MACHINE, keyPath, 0, KEY_READ, &key);
        }
        if (key)
        {
            wchar_t buffer[128];
            DWORD size = DWORD(sizeof(buffer));
            DWORD type = 0;
            if (RegQueryValueExW(key, L"MachineGuid", 0, &type,
                                 reinterpret_cast<LPBYTE>(buffer), &size) == ERROR_SUCCESS
                && (type == REG_SZ || type == REG_EXPAND_SZ))
            {
                size_t chars = size / sizeof(wchar_t);
                while (chars > 0 && buffer[chars - 1] == 0)
                    --chars;
                guid = QString::fromWCharArray(buffer, int(chars)).trimmed();
            }
            RegCloseKey(key);
        }
    }
    if (!guid.isEmpty())
        parts.append(QString::fromUtf8("guid:") + guid);

    wchar_t windowsDir[MAX_PATH];
    const UINT dirLen = GetWindowsDirectoryW(windowsDir, MAX_PATH);
    if (dirLen > 0 && dirLen < MAX_PATH)
    {
        wchar_t root[8];
        root[0] = windowsDir[0];
        root[1] = L':';
        root[2] = L'\\';
        root[3] = 0;
        DWORD serial = 0;
        if (GetVolumeInformationW(root, 0, 0, &serial, 0, 0, 0, 0))
            parts.append(QString::fromUtf8("vol:%1").arg(serial, 8, 16, QChar('0')));
    }
#else
    const char *paths[] = {
        "/sys/class/dmi/id/product_uuid",
        "/sys/class/dmi/id/product_serial",
        "/sys/class/dmi/id/board_serial",
        "/etc/machine-id"
    };
    for (int i = 0; i < 4; ++i)
    {
        QFile file(QString::fromUtf8(paths[i]));
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString text = QString::fromUtf8(file.readAll()).trimmed();
        if (text.isEmpty() || text == QString::fromUtf8("None"))
            continue;
        parts.append(QString::fromUtf8(paths[i]) + QString::fromUtf8("=") + text);
    }
#endif

    if (parts.isEmpty())
        parts.append(QString::fromUtf8("unique-machine-fallback"));
    cached = parts.join(QString::fromUtf8("|")).toUtf8();
    return cached;
}

//----------------------------------------------

static void deriveKeysFor(const QByteArray &material, QByteArray *encKey, QByteArray *macKey)
{
    *encKey = QCryptographicHash::hash(QByteArray("unique.secret.enc.v1\n") + material,
                                      QCryptographicHash::Sha256);
    *macKey = QCryptographicHash::hash(QByteArray("unique.secret.mac.v1\n") + material,
                                      QCryptographicHash::Sha256);
}

static void deriveKeys(QByteArray *encKey, QByteArray *macKey)
{
    deriveKeysFor(machineMaterial(), encKey, macKey);
}

// A build that could not read MachineGuid sealed keys with the same material
// minus the guid part. Keeping that variant reachable means a switch between
// the 32-bit and the 64-bit build does not lose the stored tokens.
static QByteArray materialWithoutGuid()
{
    const QStringList all = QString::fromUtf8(machineMaterial())
                                .split(QChar('|'), QString::SkipEmptyParts);
    QStringList kept;
    for (int i = 0; i < all.size(); ++i)
    {
        if (!all.at(i).startsWith(QString::fromUtf8("guid:")))
            kept.append(all.at(i));
    }
    if (kept.isEmpty())
        return QByteArray();
    return kept.join(QString::fromUtf8("|")).toUtf8();
}

//----------------------------------------------

static QByteArray randomBytes(int size)
{
    QByteArray out(size, 0);
    if (size <= 0)
        return out;

#ifdef Q_OS_WIN
    typedef LONG (WINAPI *GenFn)(void *, unsigned char *, ULONG, ULONG);
    HMODULE bcrypt = LoadLibraryW(L"bcrypt.dll");
    GenFn gen = 0;
    if (bcrypt)
        gen = (GenFn)GetProcAddress(bcrypt, "BCryptGenRandom");
    if (gen)
    {
        const LONG status = gen(0, reinterpret_cast<unsigned char *>(out.data()),
                                ULONG(size), 0x00000002);
        if (status == 0)
            return out;
    }
#else
    QFile urandom(QString::fromUtf8("/dev/urandom"));
    if (urandom.open(QIODevice::ReadOnly))
    {
        const QByteArray got = urandom.read(size);
        if (got.size() == size)
            return got;
    }
#endif

    for (int i = 0; i < size; ++i)
        out[i] = char(qrand() & 0xff);
    return out;
}

//----------------------------------------------

#ifdef Q_OS_WIN

static QByteArray winCrypt(const QByteArray &key, const QByteArray &iv,
                           const QByteArray &input, bool decrypt)
{
    typedef LONG (WINAPI *OpenFn)(void **, const wchar_t *, const wchar_t *, ULONG);
    typedef LONG (WINAPI *CloseFn)(void *, ULONG);
    typedef LONG (WINAPI *SetPropFn)(void *, const wchar_t *, unsigned char *, ULONG, ULONG);
    typedef LONG (WINAPI *GetPropFn)(void *, const wchar_t *, unsigned char *, ULONG, ULONG *, ULONG);
    typedef LONG (WINAPI *MakeKeyFn)(void *, void **, unsigned char *, ULONG,
                                    unsigned char *, ULONG, ULONG);
    typedef LONG (WINAPI *DestroyKeyFn)(void *);
    typedef LONG (WINAPI *CryptFn)(void *, unsigned char *, ULONG, void *,
                                  unsigned char *, ULONG, unsigned char *, ULONG,
                                  ULONG *, ULONG);

    HMODULE bcrypt = LoadLibraryW(L"bcrypt.dll");
    if (!bcrypt)
        return QByteArray();
    OpenFn openAlg = (OpenFn)GetProcAddress(bcrypt, "BCryptOpenAlgorithmProvider");
    CloseFn closeAlg = (CloseFn)GetProcAddress(bcrypt, "BCryptCloseAlgorithmProvider");
    SetPropFn setProp = (SetPropFn)GetProcAddress(bcrypt, "BCryptSetProperty");
    GetPropFn getProp = (GetPropFn)GetProcAddress(bcrypt, "BCryptGetProperty");
    MakeKeyFn makeKey = (MakeKeyFn)GetProcAddress(bcrypt, "BCryptGenerateSymmetricKey");
    DestroyKeyFn destroyKey = (DestroyKeyFn)GetProcAddress(bcrypt, "BCryptDestroyKey");
    CryptFn crypt = (CryptFn)GetProcAddress(bcrypt, decrypt ? "BCryptDecrypt" : "BCryptEncrypt");
    if (!openAlg || !closeAlg || !setProp || !getProp || !makeKey || !destroyKey || !crypt)
        return QByteArray();

    void *alg = 0;
    if (openAlg(&alg, L"AES", 0, 0) != 0 || !alg)
        return QByteArray();

    wchar_t mode[] = L"ChainingModeCBC";
    if (setProp(alg, L"ChainingMode",
                reinterpret_cast<unsigned char *>(mode),
                ULONG(sizeof(mode)), 0) != 0)
    {
        closeAlg(alg, 0);
        return QByteArray();
    }

    ULONG objLen = 0;
    ULONG written = 0;
    if (getProp(alg, L"ObjectLength",
                reinterpret_cast<unsigned char *>(&objLen),
                ULONG(sizeof(objLen)), &written, 0) != 0 || objLen == 0)
    {
        closeAlg(alg, 0);
        return QByteArray();
    }

    QByteArray keyObject(int(objLen), 0);
    void *hkey = 0;
    QByteArray secret = key;
    if (makeKey(alg, &hkey,
                reinterpret_cast<unsigned char *>(keyObject.data()), objLen,
                reinterpret_cast<unsigned char *>(secret.data()),
                ULONG(secret.size()), 0) != 0 || !hkey)
    {
        closeAlg(alg, 0);
        return QByteArray();
    }

    QByteArray ivCopy = iv;
    ULONG outLen = 0;
    const ULONG flags = 0x00000001; // PKCS7
    crypt(hkey,
          reinterpret_cast<unsigned char *>(const_cast<char *>(input.constData())),
          ULONG(input.size()),
          0,
          reinterpret_cast<unsigned char *>(ivCopy.data()),
          ULONG(ivCopy.size()),
          0, 0, &outLen, flags);
    if (outLen == 0 || outLen > 16 * 1024 * 1024)
    {
        destroyKey(hkey);
        closeAlg(alg, 0);
        return QByteArray();
    }

    QByteArray output(int(outLen), 0);
    ivCopy = iv;
    ULONG produced = 0;
    const LONG status = crypt(hkey,
                              reinterpret_cast<unsigned char *>(const_cast<char *>(input.constData())),
                              ULONG(input.size()),
                              0,
                              reinterpret_cast<unsigned char *>(ivCopy.data()),
                              ULONG(ivCopy.size()),
                              reinterpret_cast<unsigned char *>(output.data()),
                              outLen, &produced, flags);
    destroyKey(hkey);
    closeAlg(alg, 0);
    if (status != 0 || produced == 0)
        return QByteArray();
    output.resize(int(produced));
    return output;
}

#else

static void *cryptoLib()
{
    static void *lib = 0;
    static bool tried = false;
    if (tried)
        return lib;
    tried = true;
    const char *names[] = { "libcrypto.so.3", "libcrypto.so.1.1", "libcrypto.so" };
    for (int i = 0; i < 3 && !lib; ++i)
        lib = dlopen(names[i], RTLD_LAZY);
    return lib;
}

static QByteArray linuxCrypt(const QByteArray &key, const QByteArray &iv,
                             const QByteArray &input, bool decrypt)
{
    void *lib = cryptoLib();
    if (!lib)
        return QByteArray();

    typedef const void *(*CipherFn)();
    typedef void *(*CtxNewFn)();
    typedef int (*InitFn)(void *, const void *, void *, const unsigned char *, const unsigned char *);
    typedef int (*UpdateFn)(void *, unsigned char *, int *, const unsigned char *, int);
    typedef int (*FinalFn)(void *, unsigned char *, int *);
    typedef void (*FreeFn)(void *);

    CipherFn cipherFn = (CipherFn)dlsym(lib, "EVP_aes_256_cbc");
    CtxNewFn ctxNew = (CtxNewFn)dlsym(lib, "EVP_CIPHER_CTX_new");
    InitFn init = (InitFn)dlsym(lib, decrypt ? "EVP_DecryptInit_ex" : "EVP_EncryptInit_ex");
    UpdateFn update = (UpdateFn)dlsym(lib, decrypt ? "EVP_DecryptUpdate" : "EVP_EncryptUpdate");
    FinalFn finalFn = (FinalFn)dlsym(lib, decrypt ? "EVP_DecryptFinal_ex" : "EVP_EncryptFinal_ex");
    FreeFn freeFn = (FreeFn)dlsym(lib, "EVP_CIPHER_CTX_free");
    if (!cipherFn || !ctxNew || !init || !update || !finalFn || !freeFn)
        return QByteArray();

    const void *cipher = cipherFn();
    void *ctx = ctxNew();
    if (!cipher || !ctx)
        return QByteArray();
    if (init(ctx, cipher, 0,
             reinterpret_cast<const unsigned char *>(key.constData()),
             reinterpret_cast<const unsigned char *>(iv.constData())) != 1)
    {
        freeFn(ctx);
        return QByteArray();
    }

    QByteArray output(input.size() + 32, 0);
    int written = 0;
    if (update(ctx, reinterpret_cast<unsigned char *>(output.data()), &written,
               reinterpret_cast<const unsigned char *>(input.constData()),
               input.size()) != 1)
    {
        freeFn(ctx);
        return QByteArray();
    }
    int finalLen = 0;
    if (finalFn(ctx, reinterpret_cast<unsigned char *>(output.data()) + written, &finalLen) != 1)
    {
        freeFn(ctx);
        return QByteArray();
    }
    freeFn(ctx);
    output.resize(written + finalLen);
    return output;
}

#endif

//----------------------------------------------

static QByteArray cryptBytes(const QByteArray &key, const QByteArray &iv,
                             const QByteArray &input, bool decrypt)
{
#ifdef Q_OS_WIN
    return winCrypt(key, iv, input, decrypt);
#else
    return linuxCrypt(key, iv, input, decrypt);
#endif
}

//----------------------------------------------

static QByteArray sealBytes(const QByteArray &plain)
{
    if (plain.isEmpty())
        return QByteArray();
    QByteArray encKey;
    QByteArray macKey;
    deriveKeys(&encKey, &macKey);
    const QByteArray iv = randomBytes(16);
    const QByteArray cipher = cryptBytes(encKey, iv, plain, false);
    if (iv.size() != 16 || cipher.isEmpty())
        return QByteArray();
    const QByteArray mac = QMessageAuthenticationCode::hash(iv + cipher, macKey,
                                                           QCryptographicHash::Sha256);
    if (mac.size() != 32)
        return QByteArray();
    return iv + cipher + mac;
}

//----------------------------------------------

static QByteArray openBytes(const QByteArray &blob)
{
    if (blob.size() < 16 + 16 + 32)
        return QByteArray();
    const QByteArray iv = blob.left(16);
    const QByteArray mac = blob.right(32);
    const QByteArray cipher = blob.mid(16, blob.size() - 16 - 32);
    QByteArray materials[2];
    materials[0] = machineMaterial();
    materials[1] = materialWithoutGuid();
    for (int attempt = 0; attempt < 2; ++attempt)
    {
        if (materials[attempt].isEmpty())
            continue;
        QByteArray encKey;
        QByteArray macKey;
        deriveKeysFor(materials[attempt], &encKey, &macKey);
        const QByteArray expect = QMessageAuthenticationCode::hash(iv + cipher, macKey,
                                                                  QCryptographicHash::Sha256);
        if (expect != mac)
            continue;
        const QByteArray plain = cryptBytes(encKey, iv, cipher, true);
        if (!plain.isEmpty())
            return plain;
    }
    return QByteArray();
}

//----------------------------------------------

bool SecretBox::isSealed(const QString &stored)
{
    return stored.startsWith(QString::fromLatin1(kSealPrefix));
}

//----------------------------------------------

QString SecretBox::seal(const QString &plain)
{
    if (plain.isEmpty() || isSealed(plain))
        return plain;
    const QByteArray blob = sealBytes(plain.toUtf8());
    if (blob.isEmpty())
        return plain;
    return QString::fromLatin1(kSealPrefix) + QString::fromLatin1(blob.toBase64());
}

//----------------------------------------------

QString SecretBox::open(const QString &stored, bool *ok)
{
    if (ok)
        *ok = true;
    if (stored.isEmpty())
        return QString();
    if (!isSealed(stored))
        return stored;

    const QByteArray blob = QByteArray::fromBase64(
        stored.mid(int(sizeof(kSealPrefix)) - 1).toLatin1());
    const QByteArray plain = openBytes(blob);
    if (plain.isEmpty())
    {
        if (ok)
            *ok = false;
        return QString();
    }
    return QString::fromUtf8(plain);
}
