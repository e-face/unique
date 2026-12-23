#include "speechinput.h"
//----------------------------------------------
#include "applocale.h"
//----------------------------------------------
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLibrary>
#include <QMutex>
#include <QMutexLocker>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QSysInfo>
#include <QThread>
#include <QWaitCondition>
//----------------------------------------------
#include <string.h>
//----------------------------------------------
#if defined(Q_OS_WIN)
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>
#include <objbase.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <propidl.h>

// WASAPI GUIDs are defined here so both the MinGW and the MSVC builds link
// without depending on what their uuid libraries carry.
static const GUID kClsidMMDeviceEnumerator =
    { 0xbcde0395, 0xe52f, 0x467c, { 0x8e, 0x3d, 0xc4, 0x57, 0x92, 0x91, 0x69, 0x2e } };
static const GUID kIidIMMDeviceEnumerator =
    { 0xa95664d2, 0x9614, 0x4f35, { 0xa7, 0x46, 0xde, 0x8d, 0xb6, 0x36, 0x17, 0xe6 } };
static const GUID kIidIAudioClient =
    { 0x1cb9ad4c, 0xdbfa, 0x4c32, { 0xb1, 0x78, 0xc2, 0xf5, 0x68, 0xa7, 0x03, 0xb2 } };
static const GUID kIidIAudioCaptureClient =
    { 0xc8adbd64, 0xe71e, 0x48a0, { 0xa4, 0xde, 0x18, 0x5c, 0x39, 0x5c, 0xd3, 0x17 } };
#elif defined(Q_OS_LINUX)
#include <errno.h>
#endif

//----------------------------------------------

static const int kSampleRate = 16000;
static const int kChunkBytes = 3200;

//----------------------------------------------

struct VoskModel;
struct VoskRecognizer;

typedef void (*VoskSetLog)(int level);
typedef VoskModel *(*VoskModelNew)(const char *path);
typedef void (*VoskModelFree)(VoskModel *model);
typedef VoskRecognizer *(*VoskRecNew)(VoskModel *model, float rate);
typedef void (*VoskRecFree)(VoskRecognizer *recognizer);
typedef int (*VoskAccept)(VoskRecognizer *recognizer, const char *data, int length);
typedef const char *(*VoskText)(VoskRecognizer *recognizer);

struct VoskApi
{
    VoskSetLog   setLog;
    VoskModelNew modelNew;
    VoskModelFree modelFree;
    VoskRecNew   recNew;
    VoskRecFree  recFree;
    VoskAccept   accept;
    VoskText     result;
    VoskText     partial;
    VoskText     finalResult;
    bool         ready;
};

static VoskApi g_vosk;

//----------------------------------------------

static QString voskDir()
{
    return QCoreApplication::applicationDirPath() + QString::fromLatin1("/vosk");
}

static QString voskLibraryFile()
{
#if defined(Q_OS_WIN)
    return voskDir() + QString::fromLatin1("/libvosk.dll");
#else
    return voskDir() + QString::fromLatin1("/libvosk.so");
#endif
}

static QString speechLanguage()
{
    QString lang = AppLocale::instance()->language().trimmed().toLower();
    if (lang != QString::fromLatin1("ru")
        && lang != QString::fromLatin1("en")
        && lang != QString::fromLatin1("zh"))
        lang = QString::fromLatin1("en");
    return lang;
}

static QString modelDir(const QString &language)
{
    return QCoreApplication::applicationDirPath()
           + QString::fromLatin1("/models/vosk/")
           + language;
}

static bool modelReady(const QString &language)
{
    const QString dir = modelDir(language);
    return QFileInfo::exists(dir + QString::fromLatin1("/conf/mfcc.conf"));
}

static QString jsonField(const char *json, const char *key)
{
    if (!json || !json[0])
        return QString();
    const QJsonDocument doc = QJsonDocument::fromJson(QByteArray(json));
    if (!doc.isObject())
        return QString();
    return doc.object().value(QString::fromLatin1(key)).toString().trimmed();
}

//----------------------------------------------

#if defined(Q_OS_WIN)

static bool loadVoskSymbol(HMODULE module, void **target, const char *name)
{
    *target = reinterpret_cast<void *>(GetProcAddress(module, name));
    return *target != 0;
}

static bool ensureVoskLoaded()
{
    if (g_vosk.ready)
        return true;
    // LoadLibraryEx ignores the DLL directory when the path uses '/'.
    const QString path = QDir::toNativeSeparators(voskLibraryFile());
    if (!QFileInfo::exists(path))
        return false;
    HMODULE module = LoadLibraryExW(reinterpret_cast<LPCWSTR>(path.utf16()),
                                    0,
                                    LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!module)
        return false;
    bool ok = true;
    ok = loadVoskSymbol(module, reinterpret_cast<void **>(&g_vosk.setLog), "vosk_set_log_level") && ok;
    ok = loadVoskSymbol(module, reinterpret_cast<void **>(&g_vosk.modelNew), "vosk_model_new") && ok;
    ok = loadVoskSymbol(module, reinterpret_cast<void **>(&g_vosk.modelFree), "vosk_model_free") && ok;
    ok = loadVoskSymbol(module, reinterpret_cast<void **>(&g_vosk.recNew), "vosk_recognizer_new") && ok;
    ok = loadVoskSymbol(module, reinterpret_cast<void **>(&g_vosk.recFree), "vosk_recognizer_free") && ok;
    ok = loadVoskSymbol(module, reinterpret_cast<void **>(&g_vosk.accept), "vosk_recognizer_accept_waveform") && ok;
    ok = loadVoskSymbol(module, reinterpret_cast<void **>(&g_vosk.result), "vosk_recognizer_result") && ok;
    ok = loadVoskSymbol(module, reinterpret_cast<void **>(&g_vosk.partial), "vosk_recognizer_partial_result") && ok;
    ok = loadVoskSymbol(module, reinterpret_cast<void **>(&g_vosk.finalResult), "vosk_recognizer_final_result") && ok;
    if (!ok)
    {
        FreeLibrary(module);
        return false;
    }
    g_vosk.setLog(-1);
    g_vosk.ready = true;
    return true;
}

#elif defined(Q_OS_LINUX)

static QLibrary *voskLibrary()
{
    static QLibrary *lib = new QLibrary();
    return lib;
}

static bool loadVoskSymbol(QLibrary *lib, void **target, const char *name)
{
    *target = reinterpret_cast<void *>(lib->resolve(name));
    return *target != 0;
}

static bool ensureVoskLoaded()
{
    if (g_vosk.ready)
        return true;
    const QString path = voskLibraryFile();
    if (!QFileInfo::exists(path))
        return false;
    QLibrary *lib = voskLibrary();
    lib->setFileName(path);
    if (!lib->load())
        return false;
    bool ok = true;
    ok = loadVoskSymbol(lib, reinterpret_cast<void **>(&g_vosk.setLog), "vosk_set_log_level") && ok;
    ok = loadVoskSymbol(lib, reinterpret_cast<void **>(&g_vosk.modelNew), "vosk_model_new") && ok;
    ok = loadVoskSymbol(lib, reinterpret_cast<void **>(&g_vosk.modelFree), "vosk_model_free") && ok;
    ok = loadVoskSymbol(lib, reinterpret_cast<void **>(&g_vosk.recNew), "vosk_recognizer_new") && ok;
    ok = loadVoskSymbol(lib, reinterpret_cast<void **>(&g_vosk.recFree), "vosk_recognizer_free") && ok;
    ok = loadVoskSymbol(lib, reinterpret_cast<void **>(&g_vosk.accept), "vosk_recognizer_accept_waveform") && ok;
    ok = loadVoskSymbol(lib, reinterpret_cast<void **>(&g_vosk.result), "vosk_recognizer_result") && ok;
    ok = loadVoskSymbol(lib, reinterpret_cast<void **>(&g_vosk.partial), "vosk_recognizer_partial_result") && ok;
    ok = loadVoskSymbol(lib, reinterpret_cast<void **>(&g_vosk.finalResult), "vosk_recognizer_final_result") && ok;
    if (!ok)
    {
        lib->unload();
        return false;
    }
    g_vosk.setLog(-1);
    g_vosk.ready = true;
    return true;
}

#else

static bool ensureVoskLoaded()
{
    return false;
}

#endif

//----------------------------------------------

QIcon microphoneIcon(const QColor &color)
{
    QPixmap pix(36, 36);
    pix.fill(Qt::transparent);
    QPainter painter(&pix);
    painter.setRenderHint(QPainter::Antialiasing, true);
    QPen pen(color);
    pen.setWidthF(1.8);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    painter.setPen(pen);
    painter.setBrush(Qt::NoBrush);
    painter.drawRoundedRect(QRectF(14, 6, 8, 13), 4, 4);
    QPainterPath cradle;
    cradle.moveTo(10.5, 15);
    cradle.cubicTo(10.5, 23, 25.5, 23, 25.5, 15);
    painter.drawPath(cradle);
    painter.drawLine(QPointF(18, 23), QPointF(18, 28));
    painter.drawLine(QPointF(13, 28), QPointF(23, 28));
    painter.end();
    return QIcon(pix);
}

//----------------------------------------------

class SpeechInput::Engine : public QThread
{
public:
    explicit Engine(SpeechInput *owner)
        : QThread(owner)
        , _owner(owner)
        , _model(0)
        , _run(false)
        , _quit(false)
        , _stop(0)
    {
    }

    void requestStart(const QString &language)
    {
        QMutexLocker locker(&_mutex);
        _language = language;
        _stop.store(0);
        _transcript.clear();
        _run = true;
        _cond.wakeAll();
    }

    void requestStop()
    {
        _stop.store(1);
        QMutexLocker locker(&_mutex);
        _cond.wakeAll();
    }

    void requestQuit()
    {
        _stop.store(1);
        QMutexLocker locker(&_mutex);
        _quit = true;
        _cond.wakeAll();
    }

    void waitUntilIdle()
    {
        QMutexLocker locker(&_mutex);
        while (_run)
            _cond.wait(&_mutex);
    }

    QString transcript() const
    {
        QMutexLocker locker(&_mutex);
        return _transcript;
    }

protected:
    virtual void run()
    {
        if (!ensureVoskLoaded())
        {
            QMetaObject::invokeMethod(_owner, "sltEngineFailed", Qt::QueuedConnection,
                                      Q_ARG(QString, tr("Speech recognition is unavailable: the local Vosk library is missing.")));
            QMetaObject::invokeMethod(_owner, "sltEngineEnded", Qt::QueuedConnection);
            return;
        }

        for (;;)
        {
            QString language;
            {
                QMutexLocker locker(&_mutex);
                while (!_run && !_quit)
                    _cond.wait(&_mutex);
                if (_quit)
                    break;
                language = _language;
                _transcript.clear();
            }

            const QString problem = recognize(language);
            {
                QMutexLocker locker(&_mutex);
                _run = false;
                _cond.wakeAll();
            }
            if (!problem.isEmpty())
            {
                QMetaObject::invokeMethod(_owner, "sltEngineFailed", Qt::QueuedConnection,
                                          Q_ARG(QString, problem));
            }
            QMetaObject::invokeMethod(_owner, "sltEngineEnded", Qt::QueuedConnection);
        }

        if (_model && g_vosk.modelFree)
        {
            g_vosk.modelFree(_model);
            _model = 0;
            _modelLang.clear();
        }
    }

private:
    void publish(const QString &text)
    {
        {
            QMutexLocker locker(&_mutex);
            if (_transcript == text)
                return;
            _transcript = text;
        }
        QMetaObject::invokeMethod(_owner, "sltEngineText", Qt::QueuedConnection,
                                  Q_ARG(QString, text));
    }

    void appendPiece(QString *committed, QString *lastPiece, const QString &piece)
    {
        const QString trimmed = piece.trimmed();
        if (trimmed.isEmpty() || trimmed == *lastPiece)
            return;
        if (!committed->isEmpty())
            *committed += QLatin1Char(' ');
        *committed += trimmed;
        *lastPiece = trimmed;
    }

    void feed(VoskRecognizer *recognizer, const char *data, int length,
              QString *committed, QString *lastPiece)
    {
        if (!recognizer || length <= 0)
            return;
        const int ended = g_vosk.accept(recognizer, data, length);
        if (ended)
            appendPiece(committed, lastPiece, jsonField(g_vosk.result(recognizer), "text"));
        QString spoken = *committed;
        if (!ended)
        {
            const QString partial = jsonField(g_vosk.partial(recognizer), "partial");
            if (!partial.isEmpty())
            {
                if (!spoken.isEmpty())
                    spoken += QLatin1Char(' ');
                spoken += partial;
            }
        }
        publish(spoken);
    }

    QString recognize(const QString &language)
    {
        if (!modelReady(language))
        {
            return tr("No recognition model for language %1. Put it in %2.")
                   .arg(language, QDir::toNativeSeparators(modelDir(language)));
        }
        if (_modelLang != language)
        {
            if (_model)
                g_vosk.modelFree(_model);
            const QByteArray encoded = QFile::encodeName(modelDir(language));
            _model = g_vosk.modelNew(encoded.constData());
            _modelLang = language;
        }
        if (!_model)
        {
            return tr("No recognition model for language %1. Put it in %2.")
                   .arg(language, QDir::toNativeSeparators(modelDir(language)));
        }

        VoskRecognizer *recognizer = g_vosk.recNew(_model, float(kSampleRate));
        if (!recognizer)
            return tr("Speech recognition is unavailable: the local Vosk library is missing.");

        QString committed;
        QString lastPiece;
        const QString problem = capture(recognizer, &committed, &lastPiece);
        appendPiece(&committed, &lastPiece,
                    jsonField(g_vosk.finalResult(recognizer), "text"));
        publish(committed);
        g_vosk.recFree(recognizer);
        return problem;
    }

    QString capture(VoskRecognizer *recognizer, QString *committed, QString *lastPiece);

    SpeechInput   *_owner;
    VoskModel     *_model;
    QString        _modelLang;
    mutable QMutex _mutex;
    QWaitCondition _cond;
    QString        _language;
    QString        _transcript;
    bool           _run;
    bool           _quit;
    QAtomicInt     _stop;
};

//----------------------------------------------

#if defined(Q_OS_WIN)
/** Linear resampler from the device format to the 16 kHz mono Vosk expects. */
struct MicResampler
{
    MicResampler()
        : channels(1)
        , rate(kSampleRate)
        , pos(0.0)
    {
    }

    int    channels;
    int    rate;
    double pos;

    QByteArray toVosk(const QByteArray &raw)
    {
        const int frameBytes = 2 * channels;
        const int frames = frameBytes > 0 ? raw.size() / frameBytes : 0;
        if (frames <= 0)
            return QByteArray();
        QByteArray mono;
        mono.resize(frames * 2);
        short *dst = reinterpret_cast<short *>(mono.data());
        const short *src = reinterpret_cast<const short *>(raw.constData());
        for (int i = 0; i < frames; ++i)
        {
            if (channels == 1)
            {
                dst[i] = src[i];
                continue;
            }
            int sum = 0;
            for (int c = 0; c < channels; ++c)
                sum += src[i * channels + c];
            dst[i] = short(sum / channels);
        }
        if (rate == kSampleRate)
        {
            pos = 0.0;
            return mono;
        }
        const double step = double(rate) / double(kSampleRate);
        QByteArray out;
        out.reserve((frames * kSampleRate / rate + 2) * 2);
        double p = pos;
        while (p + 1.0 < double(frames))
        {
            const int index = int(p);
            const double part = p - index;
            const double value = dst[index] + (dst[index + 1] - dst[index]) * part;
            const short sample = short(value);
            out.append(reinterpret_cast<const char *>(&sample), 2);
            p += step;
        }
        pos = p - double(frames);
        if (pos < 0.0)
            pos = 0.0;
        return out;
    }
};

//----------------------------------------------

static WAVEFORMATEX pcmFormat(int rate, int channels)
{
    WAVEFORMATEX value;
    memset(&value, 0, sizeof(value));
    value.wFormatTag = WAVE_FORMAT_PCM;
    value.nChannels = WORD(channels);
    value.nSamplesPerSec = DWORD(rate);
    value.wBitsPerSample = 16;
    value.nBlockAlign = WORD(2 * channels);
    value.nAvgBytesPerSec = DWORD(rate * 2 * channels);
    return value;
}

/** Reason reported by the system for a failed waveIn call. */
static QString waveInErrorText(MMRESULT code)
{
    wchar_t buffer[MAXERRORLENGTH];
    memset(buffer, 0, sizeof(buffer));
    if (waveInGetErrorTextW(code, buffer, MAXERRORLENGTH) == MMSYSERR_NOERROR)
    {
        const QString text = QString::fromWCharArray(buffer).trimmed();
        if (!text.isEmpty())
            return text;
    }
    return QString::number(int(code));
}

/** "11 \"системной функции передан неправильный параметр.\"" */
static QString waveInCodeText(MMRESULT code)
{
    return QString::fromUtf8("%1 \"%2\"").arg(int(code)).arg(waveInErrorText(code));
}

/** HRESULT as hex with the well known audio error name. */
static QString hrText(HRESULT hr)
{
    const unsigned long u = static_cast<unsigned long>(hr);
    QString name;
    switch (u)
    {
    case 0x88890001u: name = QString::fromUtf8("AUDCLNT_E_NOT_INITIALIZED"); break;
    case 0x88890002u: name = QString::fromUtf8("AUDCLNT_E_ALREADY_INITIALIZED"); break;
    case 0x88890003u: name = QString::fromUtf8("AUDCLNT_E_WRONG_ENDPOINT_TYPE"); break;
    case 0x88890004u: name = QString::fromUtf8("AUDCLNT_E_DEVICE_INVALIDATED"); break;
    case 0x88890005u: name = QString::fromUtf8("AUDCLNT_E_NOT_STOPPED"); break;
    case 0x88890006u: name = QString::fromUtf8("AUDCLNT_E_BUFFER_TOO_LARGE"); break;
    case 0x88890007u: name = QString::fromUtf8("AUDCLNT_E_OUT_OF_ORDER"); break;
    case 0x88890008u: name = QString::fromUtf8("AUDCLNT_E_UNSUPPORTED_FORMAT"); break;
    case 0x88890009u: name = QString::fromUtf8("AUDCLNT_E_DEVICE_IN_USE"); break;
    case 0x8889000Au: name = QString::fromUtf8("AUDCLNT_E_BUFFER_ERROR"); break;
    case 0x8889000Bu: name = QString::fromUtf8("AUDCLNT_E_NO_SINGLE_PROCESS"); break;
    case 0x8889000Cu: name = QString::fromUtf8("AUDCLNT_E_BUFFER_SIZE_NOT_ALIGNED"); break;
    case 0x8889000Fu: name = QString::fromUtf8("AUDCLNT_E_INVALID_SIZE"); break;
    case 0x80070057u: name = QString::fromUtf8("E_INVALIDARG"); break;
    case 0x80004005u: name = QString::fromUtf8("E_FAIL"); break;
    case 0x8007000Eu: name = QString::fromUtf8("E_OUTOFMEMORY"); break;
    case 0x800401F0u: name = QString::fromUtf8("CO_E_NOTINITIALIZED"); break;
    default: break;
    }
    QString text = QString::fromUtf8("0x%1")
                       .arg(QString::number(u, 16).rightJustified(8, QChar('0')).toUpper());
    if (!name.isEmpty())
        text += QString::fromUtf8(" ") + name;
    return text;
}

/** Human readable description of a wave format for the diagnostics. */
static QString waveFormatText(const WAVEFORMATEX *f)
{
    if (!f)
        return QString::fromUtf8("null");
    QString text = QString::fromUtf8("tag=0x%1 ch=%2 rate=%3 bits=%4 block=%5")
                       .arg(int(f->wFormatTag), 0, 16).arg(int(f->nChannels))
                       .arg(ulong(f->nSamplesPerSec)).arg(int(f->wBitsPerSample))
                       .arg(int(f->nBlockAlign));
    if (f->wFormatTag == WAVE_FORMAT_EXTENSIBLE && f->cbSize >= 22)
    {
        const WAVEFORMATEXTENSIBLE *ext =
            reinterpret_cast<const WAVEFORMATEXTENSIBLE *>(f);
        text += QString::fromUtf8(" validBits=%1 sub=0x%2")
                    .arg(int(ext->Samples.wValidBitsPerSample))
                    .arg(ulong(ext->SubFormat.Data1), 0, 16);
    }
    return text;
}

//----------------------------------------------

struct WinMic
{
    HWAVEIN    wave;
    WAVEHDR    header[4];
    char       bytes[4][kChunkBytes];
    HANDLE     event;
    QMutex     mutex;
    QByteArray pending;
    QAtomicInt stopping;
    MicResampler resampler;
    bool       prepared[4];
};

static void CALLBACK waveCallback(HWAVEIN wave, UINT message, DWORD_PTR user,
                                  DWORD_PTR headerPtr, DWORD_PTR)
{
    Q_UNUSED(wave);
    if (message != WIM_DATA || !user || !headerPtr)
        return;
    WinMic *mic = reinterpret_cast<WinMic *>(user);
    WAVEHDR *header = reinterpret_cast<WAVEHDR *>(headerPtr);
    if (header->dwBytesRecorded > 0 && header->lpData)
    {
        QMutexLocker locker(&mic->mutex);
        mic->pending.append(header->lpData, int(header->dwBytesRecorded));
    }
    header->dwBytesRecorded = 0;
    header->dwFlags &= ~WHDR_DONE;
    if (mic->stopping.loadAcquire() == 0)
        waveInAddBuffer(mic->wave, header, sizeof(WAVEHDR));
    if (mic->event)
        SetEvent(mic->event);
}

/** Takes the finished buffers of the event/poll strategies and queues them again. */
static void consumeDoneHeaders(WinMic *mic)
{
    for (int i = 0; i < 4; ++i)
    {
        WAVEHDR *h = &mic->header[i];
        if (!(h->dwFlags & WHDR_DONE))
            continue;
        if (h->dwBytesRecorded > 0 && h->lpData)
        {
            QMutexLocker locker(&mic->mutex);
            mic->pending.append(h->lpData, int(h->dwBytesRecorded));
        }
        h->dwBytesRecorded = 0;
        h->dwFlags &= ~WHDR_DONE;
        if (mic->stopping.loadAcquire() == 0)
            waveInAddBuffer(mic->wave, h, sizeof(WAVEHDR));
    }
}

/** Releases a winmm device: every open handle and buffer is closed here. */
static void closeWinMic(WinMic *mic)
{
    mic->stopping.store(1);
    if (mic->wave)
    {
        waveInReset(mic->wave);
        waveInStop(mic->wave);
        for (int i = 0; i < 4; ++i)
        {
            if (mic->prepared[i])
            {
                waveInUnprepareHeader(mic->wave, &mic->header[i], sizeof(WAVEHDR));
                mic->prepared[i] = false;
            }
        }
        waveInClose(mic->wave);
        mic->wave = 0;
    }
    if (mic->event)
    {
        CloseHandle(mic->event);
        mic->event = 0;
    }
}

static QString winStrategyName(int strategy)
{
    if (strategy == 0)
        return QString::fromUtf8("fn");
    if (strategy == 1)
        return QString::fromUtf8("event");
    return QString::fromUtf8("poll");
}

/**
 * Tries one winmm device with one format and one callback strategy:
 * 0 = CALLBACK_FUNCTION, 1 = CALLBACK_EVENT with the event in dwCallback and
 * manual re-arming of the buffers, 2 = no callback and polling of WHDR_DONE.
 * Every failed step is appended to the diagnostics with its own name and code.
 */
template <typename Feed>
static bool runWaveInDevice(UINT device, const WAVEFORMATEX &format, int strategy,
                            QAtomicInt *stop, Feed &feed, bool probeOnly,
                            QStringList *diag)
{
    const QString tag = QString::fromUtf8("winmm[%1](%2)")
                            .arg(device == UINT(WAVE_MAPPER) ? QString::fromUtf8("mapper")
                                                             : QString::number(device))
                            .arg(winStrategyName(strategy));
    WinMic mic;
    mic.wave = 0;
    mic.event = 0;
    mic.stopping.store(0);
    memset(mic.header, 0, sizeof(mic.header));
    memset(mic.bytes, 0, sizeof(mic.bytes));
    memset(mic.prepared, 0, sizeof(mic.prepared));
    mic.resampler.channels = format.nChannels;
    mic.resampler.rate = int(format.nSamplesPerSec);
    mic.event = CreateEventW(0, FALSE, FALSE, 0);
    if (!mic.event)
    {
        diag->append(tag + QString::fromUtf8(" CreateEvent failed"));
        return false;
    }

    MMRESULT code = MMSYSERR_NOERROR;
    QString step;
    if (strategy == 0)
    {
        step = QString::fromUtf8("waveInOpen(fn)");
        code = waveInOpen(&mic.wave, device, &format,
                          reinterpret_cast<DWORD_PTR>(waveCallback),
                          reinterpret_cast<DWORD_PTR>(&mic), CALLBACK_FUNCTION);
    }
    else if (strategy == 1)
    {
        step = QString::fromUtf8("waveInOpen(event)");
        code = waveInOpen(&mic.wave, device, &format,
                          reinterpret_cast<DWORD_PTR>(mic.event), 0, CALLBACK_EVENT);
    }
    else
    {
        step = QString::fromUtf8("waveInOpen(poll)");
        code = waveInOpen(&mic.wave, device, &format, 0, 0, 0);
    }
    if (code != MMSYSERR_NOERROR)
    {
        diag->append(tag + QString::fromUtf8(" ") + step + QString::fromUtf8("=")
                     + waveInCodeText(code));
        closeWinMic(&mic);
        return false;
    }

    bool preparedAll = true;
    for (int i = 0; i < 4 && preparedAll; ++i)
    {
        memset(&mic.header[i], 0, sizeof(WAVEHDR));
        mic.header[i].lpData = mic.bytes[i];
        mic.header[i].dwBufferLength = kChunkBytes;
        code = waveInPrepareHeader(mic.wave, &mic.header[i], sizeof(WAVEHDR));
        if (code != MMSYSERR_NOERROR)
        {
            diag->append(tag + QString::fromUtf8(" waveInPrepareHeader[%1]=").arg(i)
                         + waveInCodeText(code));
            preparedAll = false;
            break;
        }
        mic.prepared[i] = true;
        code = waveInAddBuffer(mic.wave, &mic.header[i], sizeof(WAVEHDR));
        if (code != MMSYSERR_NOERROR)
        {
            diag->append(tag + QString::fromUtf8(" waveInAddBuffer[%1]=").arg(i)
                         + waveInCodeText(code));
            preparedAll = false;
            break;
        }
    }
    if (!preparedAll)
    {
        closeWinMic(&mic);
        return false;
    }

    code = waveInStart(mic.wave);
    if (code != MMSYSERR_NOERROR)
    {
        diag->append(tag + QString::fromUtf8(" waveInStart=") + waveInCodeText(code));
        closeWinMic(&mic);
        return false;
    }

    if (probeOnly)
    {
        diag->append(tag + QString::fromUtf8(" started OK (buf=%1, %2)")
                                .arg(waveFormatText(&format))
                                .arg(QString::fromUtf8("4x%1 bytes").arg(kChunkBytes)));
        closeWinMic(&mic);
        return true;
    }

    while (stop->loadAcquire() == 0)
    {
        if (strategy == 0)
        {
            WaitForSingleObject(mic.event, 200);
            mic.stopping.store(0);
        }
        else if (strategy == 1)
        {
            WaitForSingleObject(mic.event, 200);
            consumeDoneHeaders(&mic);
        }
        else
        {
            MMTIME position;
            memset(&position, 0, sizeof(position));
            waveInGetPosition(mic.wave, &position, sizeof(position));
            Sleep(10);
            consumeDoneHeaders(&mic);
        }
        QByteArray chunk;
        {
            QMutexLocker locker(&mic.mutex);
            chunk.swap(mic.pending);
        }
        if (!chunk.isEmpty())
        {
            const QByteArray pcm = mic.resampler.toVosk(chunk);
            if (!pcm.isEmpty())
                feed(pcm.constData(), pcm.size());
        }
    }

    closeWinMic(&mic);
    QByteArray tail;
    {
        QMutexLocker locker(&mic.mutex);
        tail.swap(mic.pending);
    }
    if (!tail.isEmpty())
    {
        const QByteArray pcm = mic.resampler.toVosk(tail);
        if (!pcm.isEmpty())
            feed(pcm.constData(), pcm.size());
    }
    return true;
}

/** Converts captured audio in the device format to 16-bit interleaved PCM. */
static QByteArray wasapiPcm16(const BYTE *data, UINT32 frames, DWORD flags,
                              const WAVEFORMATEX *format)
{
    if (!format)
        return QByteArray();
    const int channels = qMax(1, int(format->nChannels));
    const int bits = int(format->wBitsPerSample);
    int bytesPerSample = bits / 8;
    if (bytesPerSample <= 0)
        bytesPerSample = 2;
    int blockAlign = int(format->nBlockAlign);
    if (blockAlign < channels * bytesPerSample)
        blockAlign = channels * bytesPerSample;
    const int total = int(frames) * channels;
    QByteArray out;
    out.resize(total * 2);
    short *dst = reinterpret_cast<short *>(out.data());
    memset(dst, 0, size_t(out.size()));
    if (!data || total <= 0 || (flags & AUDCLNT_BUFFERFLAGS_SILENT))
        return out;

    bool isFloat = format->wFormatTag == WAVE_FORMAT_IEEE_FLOAT;
    int validBits = bits;
    if (format->wFormatTag == WAVE_FORMAT_EXTENSIBLE && format->cbSize >= 22)
    {
        const WAVEFORMATEXTENSIBLE *ext = reinterpret_cast<const WAVEFORMATEXTENSIBLE *>(format);
        validBits = int(ext->Samples.wValidBitsPerSample);
        if (validBits <= 0 || validBits > bits)
            validBits = bits;
        isFloat = (ext->SubFormat.Data1 == 3);      // KSDATAFORMAT_SUBTYPE_IEEE_FLOAT
    }
    Q_UNUSED(validBits);                        // PCM valid bits are left-aligned in the container

    for (int i = 0; i < int(frames); ++i)
    {
        const BYTE *frame = data + size_t(i) * size_t(blockAlign);
        for (int c = 0; c < channels; ++c)
        {
            const BYTE *sample = frame + c * bytesPerSample;
            short value = 0;
            if (isFloat && bits == 32)
            {
                float f = 0.0f;
                memcpy(&f, sample, 4);
                double v = f;
                if (v > 1.0)
                    v = 1.0;
                if (v < -1.0)
                    v = -1.0;
                value = short(v * 32767.0);
            }
            else if (bits == 16)
            {
                memcpy(&value, sample, 2);
            }
            else if (bits == 32)
            {
                qint32 v = 0;
                memcpy(&v, sample, 4);
                value = short(v >> 16);
            }
            else if (bits == 24)
            {
                const qint32 v = qint32(sample[0]) | (qint32(sample[1]) << 8)
                                 | (qint32(qint8(sample[2])) << 16);
                value = short(v >> 8);
            }
            else if (bits == 8)
                value = short((int(sample[0]) - 128) << 8);
            dst[i * channels + c] = value;
        }
    }
    return out;
}

static QString wasapiEndpointName(IMMDevice *device, QString *idOut)
{
    QString name;
    if (device)
    {
        LPWSTR id = 0;
        if (SUCCEEDED(device->GetId(&id)) && id)
        {
            if (idOut)
                *idOut = QString::fromWCharArray(id);
            CoTaskMemFree(id);
        }
        IPropertyStore *store = 0;
        if (SUCCEEDED(device->OpenPropertyStore(STGM_READ, &store)) && store)
        {
            // PKEY_Device_FriendlyName {a45c254e-df1c-4efd-8020-67d146a850e0}, 14
            PROPERTYKEY key;
            memset(&key, 0, sizeof(key));
            key.fmtid = GUID{ 0xa45c254e, 0xdf1c, 0x4efd,
                              { 0x80, 0x20, 0x67, 0xd1, 0x46, 0xa8, 0x50, 0xe0 } };
            key.pid = 14;
            PROPVARIANT var;
            PropVariantInit(&var);
            if (SUCCEEDED(store->GetValue(key, &var)) && var.vt == VT_LPWSTR && var.pwszVal)
                name = QString::fromWCharArray(var.pwszVal);
            PropVariantClear(&var);
            store->Release();
        }
    }
    return name.isEmpty() ? QString::fromUtf8("(no name)") : name;
}

static QString defaultRoleIds(IMMDeviceEnumerator *enumerator)
{
    QStringList roles;
    IMMDevice *console = 0;
    IMMDevice *comm = 0;
    HRESULT hrConsole = enumerator->GetDefaultAudioEndpoint(eCapture, eConsole, &console);
    HRESULT hrComm = enumerator->GetDefaultAudioEndpoint(eCapture, eCommunications, &comm);
    QString consoleId;
    QString commId;
    if (SUCCEEDED(hrConsole) && console)
    {
        LPWSTR id = 0;
        if (SUCCEEDED(console->GetId(&id)) && id)
        {
            consoleId = QString::fromWCharArray(id);
            CoTaskMemFree(id);
        }
        console->Release();
    }
    if (SUCCEEDED(hrComm) && comm)
    {
        LPWSTR id = 0;
        if (SUCCEEDED(comm->GetId(&id)) && id)
        {
            commId = QString::fromWCharArray(id);
            CoTaskMemFree(id);
        }
        comm->Release();
    }
    roles << QString::fromUtf8("eConsole=%1").arg(hrText(hrConsole));
    roles << QString::fromUtf8("eCommunications=%1").arg(hrText(hrComm));
    return roles.join(QString::fromUtf8(", "));
}

/** One stream of the WASAPI capture loop. Returns true when stopped by the user. */
template <typename Feed>
static bool runWasapiStream(IAudioCaptureClient *capture, IAudioClient *client,
                            const QByteArray &formatBytes, QAtomicInt *stop,
                            MicResampler *resampler, Feed &feed,
                            QStringList *diag, QString *streamError)
{
    const WAVEFORMATEX *fmt = reinterpret_cast<const WAVEFORMATEX *>(formatBytes.constData());
    resampler->channels = qMax(1, int(fmt->nChannels));
    resampler->rate = int(fmt->nSamplesPerSec);
    static const HRESULT kBufferEmpty = HRESULT(0x08890001L);
    while (stop->loadAcquire() == 0)
    {
        BYTE *data = 0;
        UINT32 frames = 0;
        DWORD flags = 0;
        UINT64 devicePos = 0;
        UINT64 qpcPos = 0;
        HRESULT hr = capture->GetBuffer(&data, &frames, &flags, &devicePos, &qpcPos);
        if (hr == S_OK)
        {
            if (frames > 0)
            {
                const QByteArray raw = wasapiPcm16(data, frames, flags, fmt);
                capture->ReleaseBuffer(frames);
                const QByteArray pcm = resampler->toVosk(raw);
                if (!pcm.isEmpty())
                    feed(pcm.constData(), pcm.size());
            }
            else
                capture->ReleaseBuffer(0);
        }
        else if (hr == kBufferEmpty)
        {
        }
        else if (hr == AUDCLNT_E_DEVICE_INVALIDATED)
        {
            *streamError = QString::fromUtf8("device invalidated (0x88890004)");
            return false;
        }
        else if (FAILED(hr))
        {
            *streamError = QString::fromUtf8("GetBuffer=") + hrText(hr);
            return false;
        }
        Sleep(10);
    }
    Q_UNUSED(client);
    Q_UNUSED(diag);
    return true;
}

struct WasapiAttempt
{
    WasapiAttempt() : mode(AUDCLNT_SHAREMODE_SHARED), flags(0), duration(0), periodicity(0) {}
    QString     label;
    AUDCLNT_SHAREMODE mode;
    DWORD       flags;
    QByteArray  format;
    REFERENCE_TIME duration;
    REFERENCE_TIME periodicity;
};

/**
 * Tries every active capture endpoint of WASAPI with several formats and modes.
 * Each step writes its HRESULT to the diagnostics. Returns true when capture
 * ran until the stop flag; probeOnly returns false (the caller reads the log).
 */
template <typename Feed>
static bool runWasapiDevice(IMMDevice *device, const QString &name, const QString &id,
                            const QString &roles, const QString &defaultsInfo,
                            QAtomicInt *stop, Feed &feed, bool probeOnly,
                            QStringList *diag)
{
    const QString head = QString::fromUtf8("WASAPI \"%1\" id=%2 roles=%3 %4")
                             .arg(name, id, roles, defaultsInfo);
    diag->append(head);

    IAudioClient *infoClient = 0;
    HRESULT hr = device->Activate(kIidIAudioClient, CLSCTX_ALL, 0,
                                  reinterpret_cast<void **>(&infoClient));
    diag->append(QString::fromUtf8("  Activate=%1").arg(hrText(hr)));
    if (FAILED(hr) || !infoClient)
        return false;

    WAVEFORMATEX *mix = 0;
    hr = infoClient->GetMixFormat(&mix);
    diag->append(QString::fromUtf8("  GetMixFormat=%1 %2")
                     .arg(hrText(hr), waveFormatText(mix)));
    REFERENCE_TIME defaultPeriod = 0;
    REFERENCE_TIME minPeriod = 0;
    hr = infoClient->GetDevicePeriod(&defaultPeriod, &minPeriod);
    diag->append(QString::fromUtf8("  GetDevicePeriod=%1 default=%2 min=%3")
                     .arg(hrText(hr)).arg(defaultPeriod).arg(minPeriod));
    if (defaultPeriod <= 0)
        defaultPeriod = 1000000;

    QList<WasapiAttempt> attempts;
    if (mix)
    {
        const int bytes = int(sizeof(WAVEFORMATEX) + mix->cbSize);
        const QByteArray mixBytes(reinterpret_cast<const char *>(mix), bytes);
        WasapiAttempt a;
        a.label = QString::fromUtf8("shared mix flags=0 dur=default");
        a.mode = AUDCLNT_SHAREMODE_SHARED;
        a.flags = 0;
        a.format = mixBytes;
        a.duration = defaultPeriod;
        a.periodicity = 0;
        attempts << a;
        a.label = QString::fromUtf8("shared mix flags=0 dur=0");
        a.duration = 0;
        attempts << a;
        a.label = QString::fromUtf8("shared mix autocvt");
        a.flags = 0x80000000u | 0x08000000u;
        a.duration = defaultPeriod;
        attempts << a;
    }
    const WAVEFORMATEX p16k1 = pcmFormat(kSampleRate, 1);
    const WAVEFORMATEX p48k1 = pcmFormat(48000, 1);
    const WAVEFORMATEX p48k2 = pcmFormat(48000, 2);
    {
        WasapiAttempt a;
        a.label = QString::fromUtf8("shared pcm16k/1 flags=0");
        a.mode = AUDCLNT_SHAREMODE_SHARED;
        a.format = QByteArray(reinterpret_cast<const char *>(&p16k1), int(sizeof(p16k1)));
        a.duration = defaultPeriod;
        attempts << a;
        a.label = QString::fromUtf8("shared pcm16k/1 autocvt");
        a.flags = 0x80000000u | 0x08000000u;
        a.duration = defaultPeriod;
        a.periodicity = 0;
        attempts << a;
        a.label = QString::fromUtf8("shared pcm48k/1 autocvt");
        a.format = QByteArray(reinterpret_cast<const char *>(&p48k1), int(sizeof(p48k1)));
        attempts << a;
        a.label = QString::fromUtf8("shared pcm48k/2 autocvt");
        a.format = QByteArray(reinterpret_cast<const char *>(&p48k2), int(sizeof(p48k2)));
        attempts << a;
        a.label = QString::fromUtf8("exclusive pcm16k/1");
        a.mode = AUDCLNT_SHAREMODE_EXCLUSIVE;
        a.flags = 0;
        a.format = QByteArray(reinterpret_cast<const char *>(&p16k1), int(sizeof(p16k1)));
        a.duration = qMax<REFERENCE_TIME>(defaultPeriod, 1000000);
        a.periodicity = a.duration;
        attempts << a;
        a.label = QString::fromUtf8("exclusive pcm48k/2");
        a.format = QByteArray(reinterpret_cast<const char *>(&p48k2), int(sizeof(p48k2)));
        a.duration = qMax<REFERENCE_TIME>(defaultPeriod, 1000000);
        a.periodicity = a.duration;
        attempts << a;
    }

    bool started = false;
    for (int ai = 0; ai < attempts.size(); ++ai)
    {
        const WasapiAttempt &a = attempts.at(ai);
        const WAVEFORMATEX *fmt = reinterpret_cast<const WAVEFORMATEX *>(a.format.constData());
        IAudioClient *client = 0;
        hr = device->Activate(kIidIAudioClient, CLSCTX_ALL, 0,
                              reinterpret_cast<void **>(&client));
        QString line = QString::fromUtf8("  [%1] Activate=%2").arg(a.label, hrText(hr));
        if (FAILED(hr) || !client)
        {
            diag->append(line);
            continue;
        }
        WAVEFORMATEX *closest = 0;
        HRESULT sup = client->IsFormatSupported(a.mode, fmt,
                                                a.mode == AUDCLNT_SHAREMODE_SHARED ? &closest : 0);
        line += QString::fromUtf8(" IsFormatSupported=%1").arg(hrText(sup));
        if (closest)
        {
            line += QString::fromUtf8(" closest={%1}").arg(waveFormatText(closest));
            CoTaskMemFree(closest);
        }
        if (a.mode == AUDCLNT_SHAREMODE_EXCLUSIVE && sup != S_OK)
        {
            line += QString::fromUtf8(" -> Initialize skipped (exclusive needs S_OK)");
            diag->append(line);
            client->Release();
            continue;
        }
        hr = client->Initialize(a.mode, a.flags, a.duration, a.periodicity, fmt, 0);
        line += QString::fromUtf8(" Initialize(flags=0x%1,dur=%2,per=%3)=%4")
                    .arg(ulong(a.flags), 0, 16).arg(a.duration).arg(a.periodicity)
                    .arg(hrText(hr));
        if (FAILED(hr))
        {
            diag->append(line);
            client->Release();
            continue;
        }
        UINT32 bufferFrames = 0;
        HRESULT hrb = client->GetBufferSize(&bufferFrames);
        line += QString::fromUtf8(" GetBufferSize=%1 frames=%2")
                    .arg(hrText(hrb)).arg(ulong(bufferFrames));
        IAudioCaptureClient *capture = 0;
        HRESULT hrs = client->GetService(kIidIAudioCaptureClient,
                                         reinterpret_cast<void **>(&capture));
        line += QString::fromUtf8(" GetService=%1").arg(hrText(hrs));
        if (FAILED(hrs) || !capture)
        {
            diag->append(line);
            client->Release();
            continue;
        }
        HRESULT hrStart = client->Start();
        line += QString::fromUtf8(" Start=%1").arg(hrText(hrStart));
        if (FAILED(hrStart))
        {
            diag->append(line);
            capture->Release();
            client->Release();
            continue;
        }
        diag->append(line + QString::fromUtf8(" => STARTED"));
        started = true;
        if (probeOnly)
        {
            client->Stop();
            capture->Release();
            client->Release();
            continue;
        }
        MicResampler resampler;
        QString streamError;
        const bool stoppedNormally = runWasapiStream(capture, client, a.format, stop,
                                                     &resampler, feed, diag, &streamError);
        client->Stop();
        capture->Release();
        client->Release();
        if (stoppedNormally)
            return true;
        diag->append(QString::fromUtf8("  [%1] stream stopped: %2").arg(a.label, streamError));
    }

    if (mix)
        CoTaskMemFree(mix);
    infoClient->Release();
    Q_UNUSED(started);
    return false;
}

/** Runs winmm then WASAPI capture; in probeOnly mode only fills the diagnostics. */
template <typename Feed>
static bool runCaptureEngine(Feed &feed, QAtomicInt *stop, bool probeOnly,
                             QStringList *diag, int *winmmCountOut, int *wasapiCountOut,
                             QString *errorOut)
{
    if (winmmCountOut)
        *winmmCountOut = 0;
    if (wasapiCountOut)
        *wasapiCountOut = -1;
    diag->append(QString::fromUtf8("OS: %1 (kernel %2, %3)")
                     .arg(QSysInfo::prettyProductName(), QSysInfo::kernelVersion(),
                          QSysInfo::currentCpuArchitecture()));

    int winmmCount = int(waveInGetNumDevs());
    if (qgetenv("UNIQUE_SPEECH_WINMM_DEVICES") == QByteArray("0"))
        winmmCount = 0;
    if (winmmCountOut)
        *winmmCountOut = winmmCount;
    diag->append(QString::fromUtf8("winmm devices: %1").arg(winmmCount));
    for (int d = 0; d < winmmCount; ++d)
    {
        WAVEINCAPSW caps;
        memset(&caps, 0, sizeof(caps));
        const MMRESULT cr = waveInGetDevCapsW(UINT(d), &caps, sizeof(caps));
        diag->append(QString::fromUtf8("winmm[%1] name=\"%2\" caps=%3 channels=%4 formats=0x%5")
                         .arg(d)
                         .arg(cr == MMSYSERR_NOERROR
                                  ? QString::fromWCharArray(caps.szPname)
                                  : QString::fromUtf8("?"),
                              cr == MMSYSERR_NOERROR ? QString::fromUtf8("ok")
                                                     : waveInCodeText(cr))
                         .arg(int(caps.wChannels))
                         .arg(uint(caps.dwFormats), 0, 16));
    }

    static const int rates[] = {16000, 48000, 44100, 32000, 22050, 8000};
    const int devAttempts = winmmCount > 0 ? winmmCount + 1 : 0;
    for (int attempt = 0; attempt < devAttempts; ++attempt)
    {
        const UINT waveDevice = (attempt == 0) ? UINT(WAVE_MAPPER) : UINT(attempt - 1);
        int maxChannels = 2;
        if (attempt > 0)
        {
            WAVEINCAPSW caps;
            memset(&caps, 0, sizeof(caps));
            if (waveInGetDevCapsW(UINT(attempt - 1), &caps, sizeof(caps)) == MMSYSERR_NOERROR
                && caps.wChannels > 0)
                maxChannels = qMin(2, int(caps.wChannels));
        }
        WAVEFORMATEX chosen;
        memset(&chosen, 0, sizeof(chosen));
        bool haveFormat = false;
        MMRESULT lastQuery = MMSYSERR_NOERROR;
        for (int ch = 1; ch <= maxChannels && !haveFormat; ++ch)
        {
            for (int ri = 0; ri < 6 && !haveFormat; ++ri)
            {
                const WAVEFORMATEX candidate = pcmFormat(rates[ri], ch);
                lastQuery = waveInOpen(0, waveDevice, &candidate, 0, 0, WAVE_FORMAT_QUERY);
                if (lastQuery == MMSYSERR_NOERROR)
                {
                    chosen = candidate;
                    haveFormat = true;
                }
            }
        }
        const QString devTag = QString::fromUtf8("winmm[%1]")
                                   .arg(attempt == 0 ? QString::fromUtf8("mapper")
                                                     : QString::number(attempt - 1));
        if (!haveFormat)
        {
            diag->append(devTag + QString::fromUtf8(" no WAVE_FORMAT_QUERY format (last=")
                                 + waveInCodeText(lastQuery) + QString::fromUtf8(")"));
            continue;
        }
        diag->append(devTag + QString::fromUtf8(" format=%1").arg(waveFormatText(&chosen)));
        for (int strategy = 0; strategy < 3; ++strategy)
        {
            const bool ok = runWaveInDevice(waveDevice, chosen, strategy, stop, feed,
                                            probeOnly, diag);
            if (ok && !probeOnly)
                return true;
        }
    }

    // WASAPI: every active capture endpoint, with its name, id, roles and steps.
    const bool coInit = SUCCEEDED(CoInitializeEx(0, COINIT_MULTITHREADED));
    IMMDeviceEnumerator *enumerator = 0;
    IMMDeviceCollection *collection = 0;
    HRESULT hr = CoCreateInstance(kClsidMMDeviceEnumerator, 0, CLSCTX_ALL,
                                  kIidIMMDeviceEnumerator,
                                  reinterpret_cast<void **>(&enumerator));
    if (SUCCEEDED(hr) && enumerator)
    {
        const QString defaults = defaultRoleIds(enumerator);
        hr = enumerator->EnumAudioEndpoints(eCapture, DEVICE_STATE_ACTIVE, &collection);
        UINT count = 0;
        if (SUCCEEDED(hr) && collection)
            collection->GetCount(&count);
        if (wasapiCountOut)
            *wasapiCountOut = int(count);
        diag->append(QString::fromUtf8("WASAPI active capture endpoints: %1 (%2; %3)")
                         .arg(int(count)).arg(hrText(hr), defaults));
        for (UINT i = 0; i < count; ++i)
        {
            IMMDevice *device = 0;
            if (FAILED(collection->Item(i, &device)) || !device)
            {
                diag->append(QString::fromUtf8("WASAPI[%1] Item failed").arg(int(i)));
                continue;
            }
            QString id;
            const QString name = wasapiEndpointName(device, &id);
            QStringList roleTags;
            QString consoleId;
            QString commId;
            IMMDevice *dc = 0;
            IMMDevice *dm = 0;
            if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eCapture, eConsole, &dc)) && dc)
            {
                LPWSTR p = 0;
                if (SUCCEEDED(dc->GetId(&p)) && p)
                {
                    consoleId = QString::fromWCharArray(p);
                    CoTaskMemFree(p);
                }
                dc->Release();
            }
            if (SUCCEEDED(enumerator->GetDefaultAudioEndpoint(eCapture, eCommunications, &dm)) && dm)
            {
                LPWSTR p = 0;
                if (SUCCEEDED(dm->GetId(&p)) && p)
                {
                    commId = QString::fromWCharArray(p);
                    CoTaskMemFree(p);
                }
                dm->Release();
            }
            if (!consoleId.isEmpty() && id == consoleId)
                roleTags << QString::fromUtf8("default(eConsole)");
            if (!commId.isEmpty() && id == commId)
                roleTags << QString::fromUtf8("default(eCommunications)");
            if (roleTags.isEmpty())
                roleTags << QString::fromUtf8("other");
            const QString roleText = roleTags.join(QString::fromUtf8("+"));
            const bool ok = runWasapiDevice(device, name, id, roleText, defaults,
                                            stop, feed, probeOnly, diag);
            device->Release();
            if (ok && !probeOnly)
            {
                if (collection)
                    collection->Release();
                if (enumerator)
                    enumerator->Release();
                if (coInit)
                    CoUninitialize();
                return true;
            }
        }
    }
    else
        diag->append(QString::fromUtf8("WASAPI enumerator: %1").arg(hrText(hr)));

    if (collection)
        collection->Release();
    if (enumerator)
        enumerator->Release();
    if (coInit)
        CoUninitialize();

    if (!probeOnly && errorOut)
        errorOut->clear();
    return false;
}

QString SpeechInput::Engine::capture(VoskRecognizer *recognizer, QString *committed,
                                     QString *lastPiece)
{
    QStringList diag;
    int winmmCount = 0;
    int wasapiCount = -1;
    QString unusedError;
    auto sink = [this, recognizer, committed, lastPiece](const char *data, int length) {
        this->feed(recognizer, data, length, committed, lastPiece);
    };
    const bool ok = runCaptureEngine(sink, &_stop, false, &diag, &winmmCount,
                                     &wasapiCount, &unusedError);
    if (ok)
        return QString();
    QString text = tr("Microphone not found.")
                   + QString::fromUtf8(" (winmm: %1, WASAPI: %2)\n")
                         .arg(winmmCount).arg(wasapiCount);
    text += diag.join(QString::fromUtf8("\n"));
    return text;
}

QString SpeechInput::microphoneDiagnostics()
{
    QStringList diag;
    int winmmCount = 0;
    int wasapiCount = -1;
    QString error;
    QAtomicInt stop(0);
    auto feed = [](const char *, int) {};
    runCaptureEngine(feed, &stop, true, &diag, &winmmCount, &wasapiCount, &error);
    QStringList lines;
    lines << QString::fromUtf8("Unique speech probe");
    lines << QString::fromUtf8("summary: winmm %1 device(s), WASAPI %2 active endpoint(s)")
                 .arg(winmmCount).arg(wasapiCount);
    lines << diag;
    return lines.join(QString::fromUtf8("\n"));
}

#elif defined(Q_OS_LINUX)

typedef struct _snd_pcm snd_pcm_t;
typedef long snd_pcm_sframes_t;
typedef unsigned long snd_pcm_uframes_t;
typedef int (*AlsaOpen)(snd_pcm_t **pcm, const char *name, int stream, int mode);
typedef int (*AlsaSetParams)(snd_pcm_t *pcm, int format, int access,
                             unsigned int channels, unsigned int rate,
                             int softResample, unsigned int latency);
typedef snd_pcm_sframes_t (*AlsaReadi)(snd_pcm_t *pcm, void *buffer, snd_pcm_uframes_t size);
typedef int (*AlsaRecover)(snd_pcm_t *pcm, int err, int silent);
typedef int (*AlsaClose)(snd_pcm_t *pcm);

struct AlsaApi
{
    AlsaOpen      openFn;
    AlsaSetParams setFn;
    AlsaReadi     readFn;
    AlsaRecover   recoverFn;
    AlsaClose     closeFn;
    bool          ready;
};

static AlsaApi g_alsa;

static bool ensureAlsaLoaded()
{
    if (g_alsa.ready)
        return true;
    static QLibrary *lib = new QLibrary(QString::fromLatin1("libasound.so.2"));
    if (!lib->load())
        return false;
    g_alsa.openFn = reinterpret_cast<AlsaOpen>(lib->resolve("snd_pcm_open"));
    g_alsa.setFn = reinterpret_cast<AlsaSetParams>(lib->resolve("snd_pcm_set_params"));
    g_alsa.readFn = reinterpret_cast<AlsaReadi>(lib->resolve("snd_pcm_readi"));
    g_alsa.recoverFn = reinterpret_cast<AlsaRecover>(lib->resolve("snd_pcm_recover"));
    g_alsa.closeFn = reinterpret_cast<AlsaClose>(lib->resolve("snd_pcm_close"));
    g_alsa.ready = g_alsa.openFn && g_alsa.setFn && g_alsa.readFn
                   && g_alsa.recoverFn && g_alsa.closeFn;
    return g_alsa.ready;
}

QString SpeechInput::Engine::capture(VoskRecognizer *recognizer, QString *committed,
                                     QString *lastPiece)
{
    if (!ensureAlsaLoaded())
        return tr("Microphone not found.");

    // ALSA enum values are stable: capture, S16_LE, interleaved.
    const int streamCapture = 1;
    const int formatS16Le = 2;
    const int accessInterleaved = 3;

    snd_pcm_t *pcm = 0;
    AlsaOpen openFn = g_alsa.openFn;
    AlsaSetParams setFn = g_alsa.setFn;
    AlsaReadi readFn = g_alsa.readFn;
    AlsaRecover recoverFn = g_alsa.recoverFn;
    AlsaClose closeFn = g_alsa.closeFn;

    if (openFn(&pcm, "default", streamCapture, 0) < 0 || !pcm)
        return tr("Microphone not found.");
    if (setFn(pcm, formatS16Le, accessInterleaved, 1, kSampleRate, 1, 100000) < 0)
    {
        closeFn(pcm);
        return tr("Failed to open the microphone.");
    }

    char buf[kChunkBytes];
    while (_stop.loadAcquire() == 0)
    {
        const snd_pcm_sframes_t frames = readFn(pcm, buf, kChunkBytes / 2);
        if (frames < 0)
        {
            recoverFn(pcm, int(frames), 1);
            continue;
        }
        if (frames == 0)
            continue;
        feed(recognizer, buf, int(frames) * 2, committed, lastPiece);
    }
    closeFn(pcm);
    return QString();
}

#else

QString SpeechInput::Engine::capture(VoskRecognizer *recognizer, QString *committed,
                                     QString *lastPiece)
{
    Q_UNUSED(recognizer);
    Q_UNUSED(committed);
    Q_UNUSED(lastPiece);
    return tr("Microphone not found.");
}

#endif

#if !defined(Q_OS_WIN)
QString SpeechInput::microphoneDiagnostics()
{
    return QString::fromUtf8("Speech capture diagnostics are implemented on Windows only.");
}
#endif

//----------------------------------------------

SpeechInput::SpeechInput(QObject *parent)
    : QObject(parent)
    , _engine(0)
    , _listening(false)
{
    _engine = new Engine(this);
}

SpeechInput::~SpeechInput()
{
    if (!_engine)
        return;
    if (_engine->isRunning())
    {
        _engine->requestQuit();
        _engine->wait(15000);
    }
    delete _engine;
    _engine = 0;
}

bool SpeechInput::isListening() const
{
    return _listening;
}

QString SpeechInput::availabilityError() const
{
    if (!QFileInfo::exists(voskLibraryFile()))
        return tr("Speech recognition is unavailable: the local Vosk library is missing.");
    const QString language = speechLanguage();
    if (!modelReady(language))
    {
        return tr("No recognition model for language %1. Put it in %2.")
               .arg(language, QDir::toNativeSeparators(modelDir(language)));
    }
    return QString();
}

bool SpeechInput::start(QString *error)
{
    if (_listening)
        return true;
    const QString problem = availabilityError();
    if (!problem.isEmpty())
    {
        if (error)
            *error = problem;
        return false;
    }
    _latest.clear();
    _engine->requestStart(speechLanguage());
    if (!_engine->isRunning())
        _engine->start();
    _listening = true;
    emit listeningChanged(true);
    return true;
}

QString SpeechInput::stop()
{
    if (!_engine)
        return _latest;
    if (!_listening)
        return _latest;
    _engine->requestStop();
    _engine->waitUntilIdle();
    _latest = _engine->transcript();
    _listening = false;
    emit listeningChanged(false);
    return _latest;
}

void SpeechInput::sltEngineText(QString text)
{
    _latest = text;
    if (_listening)
        emit transcriptChanged(text);
}

void SpeechInput::sltEngineFailed(QString message)
{
    emit failed(message);
}

void SpeechInput::sltEngineEnded()
{
    if (!_listening)
        return;
    _latest = _engine->transcript();
    _listening = false;
    emit listeningChanged(false);
}

//----------------------------------------------
