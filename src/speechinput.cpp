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
    if (mic->stopping.loadAcquire() == 0)
        waveInAddBuffer(mic->wave, header, sizeof(WAVEHDR));
    if (mic->event)
        SetEvent(mic->event);
}

QString SpeechInput::Engine::capture(VoskRecognizer *recognizer, QString *committed,
                                     QString *lastPiece)
{
    if (waveInGetNumDevs() == 0)
        return tr("Microphone not found.");

    WinMic mic;
    mic.wave = 0;
    mic.event = 0;
    memset(mic.header, 0, sizeof(mic.header));
    memset(mic.bytes, 0, sizeof(mic.bytes));
    mic.stopping.store(0);
    mic.event = CreateEventW(0, FALSE, FALSE, 0);
    if (!mic.event)
        return tr("Failed to open the microphone.");

    // The default device rarely accepts 16 kHz mono as is: USB and Bluetooth
    // headsets often offer only 32/44.1/48 kHz, and mono may be missing too.
    // Probe what the device accepts and convert to the 16 kHz mono Vosk wants.
    static const int rates[] = {16000, 32000, 44100, 48000, 22050, 8000};
    static const int channels[] = {1, 2};
    WAVEFORMATEX format;
    memset(&format, 0, sizeof(format));
    int chosenRate = 0;
    int chosenChannels = 0;
    MMRESULT probe = MMSYSERR_NOERROR;
    for (int ci = 0; ci < 2 && chosenRate == 0; ++ci)
    {
        for (int ri = 0; ri < 6 && chosenRate == 0; ++ri)
        {
            const WAVEFORMATEX candidate = pcmFormat(rates[ri], channels[ci]);
            probe = waveInOpen(0, WAVE_MAPPER, &candidate, 0, 0, WAVE_FORMAT_QUERY);
            if (probe == MMSYSERR_NOERROR)
            {
                format = candidate;
                chosenRate = rates[ri];
                chosenChannels = channels[ci];
            }
        }
    }
    if (chosenRate == 0)
    {
        CloseHandle(mic.event);
        return tr("Failed to open the microphone.") + QString::fromLatin1(": ")
               + waveInErrorText(probe);
    }
    mic.resampler.channels = chosenChannels;
    mic.resampler.rate = chosenRate;

    MMRESULT opened = waveInOpen(&mic.wave,
                                 WAVE_MAPPER,
                                 &format,
                                 reinterpret_cast<DWORD_PTR>(waveCallback),
                                 reinterpret_cast<DWORD_PTR>(&mic),
                                 CALLBACK_FUNCTION);
    if (opened != MMSYSERR_NOERROR)
    {
        CloseHandle(mic.event);
        return tr("Failed to open the microphone.") + QString::fromLatin1(": ")
               + waveInErrorText(opened);
    }

    bool prepared = true;
    MMRESULT startCode = MMSYSERR_NOERROR;
    for (int i = 0; i < 4; ++i)
    {
        memset(&mic.header[i], 0, sizeof(WAVEHDR));
        mic.header[i].lpData = mic.bytes[i];
        mic.header[i].dwBufferLength = kChunkBytes;
        startCode = waveInPrepareHeader(mic.wave, &mic.header[i], sizeof(WAVEHDR));
        if (startCode == MMSYSERR_NOERROR)
            startCode = waveInAddBuffer(mic.wave, &mic.header[i], sizeof(WAVEHDR));
        if (startCode != MMSYSERR_NOERROR)
            prepared = false;
    }
    if (prepared)
        startCode = waveInStart(mic.wave);
    if (!prepared || startCode != MMSYSERR_NOERROR)
    {
        mic.stopping.store(1);
        waveInReset(mic.wave);
        for (int i = 0; i < 4; ++i)
            waveInUnprepareHeader(mic.wave, &mic.header[i], sizeof(WAVEHDR));
        waveInClose(mic.wave);
        CloseHandle(mic.event);
        return tr("Failed to open the microphone.") + QString::fromLatin1(": ")
               + waveInErrorText(startCode);
    }

    while (_stop.loadAcquire() == 0)
    {
        WaitForSingleObject(mic.event, 200);
        QByteArray chunk;
        {
            QMutexLocker locker(&mic.mutex);
            chunk.swap(mic.pending);
        }
        if (!chunk.isEmpty())
        {
            const QByteArray pcm = mic.resampler.toVosk(chunk);
            if (!pcm.isEmpty())
                feed(recognizer, pcm.constData(), pcm.size(), committed, lastPiece);
        }
    }

    mic.stopping.store(1);
    waveInReset(mic.wave);
    waveInStop(mic.wave);
    for (int i = 0; i < 4; ++i)
        waveInUnprepareHeader(mic.wave, &mic.header[i], sizeof(WAVEHDR));
    waveInClose(mic.wave);
    CloseHandle(mic.event);

    QByteArray tail;
    {
        QMutexLocker locker(&mic.mutex);
        tail.swap(mic.pending);
    }
    if (!tail.isEmpty())
    {
        const QByteArray pcm = mic.resampler.toVosk(tail);
        if (!pcm.isEmpty())
            feed(recognizer, pcm.constData(), pcm.size(), committed, lastPiece);
    }
    return QString();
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
