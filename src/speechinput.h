#ifndef SPEECHINPUT_H
#define SPEECHINPUT_H

//----------------------------------------------
#include <QColor>
#include <QIcon>
#include <QObject>
#include <QString>

//----------------------------------------------

/** Microphone glyph for the composer button. */
QIcon microphoneIcon(const QColor &color);

//----------------------------------------------

/**
 * @brief Local speech recognition for the query field.
 *
 * Audio stays on this machine. Vosk runs offline from vosk/ next to the
 * executable and a model in models/vosk/<language>.
 */
class SpeechInput : public QObject
{
    Q_OBJECT

public:
    explicit SpeechInput(QObject *parent = 0);
    ~SpeechInput();

    bool isListening() const;
    /** Empty string when recognition can start. */
    QString availabilityError() const;
    bool start(QString *error);
    /** Stop the microphone and return the recognized words. */
    QString stop();
    /**
     * Detailed report about the capture devices of this machine: Windows
     * version, winmm devices and every WASAPI endpoint with the result of each
     * step (Activate, GetMixFormat, Initialize, GetService, Start). It opens the
     * devices briefly but does not start speech recognition; the speech probe
     * prints it for a user who reports a microphone problem.
     */
    static QString microphoneDiagnostics();

signals:
    void transcriptChanged(const QString &text);
    void failed(const QString &message);
    void listeningChanged(bool on);

private slots:
    void sltEngineText(QString text);
    void sltEngineFailed(QString message);
    void sltEngineEnded();

private:
    class Engine;

    Engine *_engine;
    bool    _listening;
    QString _latest;
};

#endif // SPEECHINPUT_H
