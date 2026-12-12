#ifndef BROWSERLAUNCHER_H
#define BROWSERLAUNCHER_H

#include <QByteArray>
#include <QObject>
#include <QString>

class QTemporaryDir;
class QProcess;

//----------------------------------------------

/**
 * @brief One headless browser process for the whole program.
 *
 * The launcher picks a free port, makes a throwaway profile folder and starts
 * the browser with the DevTools port open. ensureStarted() is idempotent: a
 * second call returns the running process instead of a second browser.
 */
class BrowserLauncher : public QObject
{
    Q_OBJECT

public:
    static BrowserLauncher *instance();

    bool    isRunning() const;

    /**
     * @brief Start the browser if it is not running.
     *
     * @param headless false opens a normal visible window with the DevTools port.
     * @param profilePath a folder that stays after the browser stops; empty means a
     *                    throwaway folder in %TEMP% that is removed on stop.
     * @return false with @a error set.
     */
    bool    ensureStarted(QString *error, bool headless = true,
                          const QString &profilePath = QString());
    bool    headless() const { return _headless; }

    /// Terminate the process and remove the throwaway profile.
    void    stop();

    QString executable() const { return _executable; }
    QString family() const { return _family; }
    QString profileDir() const;
    int     port() const { return _port; }
    QString httpEndpoint() const;
    QString devtoolsLine() const { return _devtoolsLine; }
    QString startError() const { return _startError; }

signals:
    void    stopped();

private slots:
    void    sltReadStandardError();

private:
    explicit BrowserLauncher(QObject *parent = 0);

    bool    waitForDevtools(QString *error);
    QString logTail() const;

    QProcess       *_process;
    QTemporaryDir  *_profile;
    QString         _profilePath;
    QString         _executable;
    QString         _family;
    QString         _devtoolsLine;
    QString         _startError;
    QByteArray      _log;
    int             _port;
    bool            _headless;
};

#endif // BROWSERLAUNCHER_H
