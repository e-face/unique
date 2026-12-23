#ifndef LOCALSERVER_H
#define LOCALSERVER_H

#include <QObject>
#include <QHash>
#include <QSet>
#include <QProcess>
#include <QString>

class QTimer;
struct LocalModel;

/**
 * @brief Runs the bundled llama.cpp server for a catalog model.
 *
 * The server binary lives in the package next to the program: <app dir>/llm/
 * (llama-server.exe on Windows, llama-server on Linux). The path is taken from the
 * application folder, never from the Qt paths, so a 32-bit Unique starts the
 * 64-bit server as a separate process. One server per model, on the port of the
 * catalog entry; a server that already answers on that port is reused. Servers
 * stop after ten minutes without a request and when the program quits.
 */
class LocalServer : public QObject
{
    Q_OBJECT
public:
    static LocalServer *instance();

    /** Path of the bundled server binary (<app dir>/llm/llama-server[.exe]). */
    QString serverBinary() const;
    bool binaryAvailable() const;
    /** Path of the GPU (Vulkan) server binary: <app dir>/llm/vulkan/llama-server[.exe]. */
    QString gpuServerBinary() const;
    bool gpuBinaryAvailable() const;
    /** Working directory of the GPU build (the folder with ggml-vulkan.dll). */
    QString gpuServerDir() const;
    /** Total dedicated video memory of the biggest display adapter, MB (-1 unknown). */
    static qint64 videoMemoryMb();
    /**
     * Asks the Vulkan build itself: runs gpuServerBinary() with --list-devices
     * (five second limit, output kept in memory). Returns 1 when a Vulkan device
     * is listed and stores its VRAM in MB (-1 when the line has no number), 0 when
     * the build lists no Vulkan device, -1 when the probe could not be run.
     */
    int probeVulkanDevice(qint64 *vramMb) const;
    /** Video memory for the launch plan: registry first, then the probe line. */
    qint64 effectiveVideoMemoryMb() const;
    /** True when a video card usable by the Vulkan build is found on this machine. */
    bool gpuUsable() const;
    /**
     * Decides how the model server is launched right now: kind is "cpu" or "gpu",
     * binary and workDir are the server to start and its folder, args its command
     * line. Returns false with a readable message when the chosen mode refuses to
     * start the server (GPU only and not enough video memory).
     */
    bool launchPlan(const QString &modelId, QString *kind, QString *binary,
                    QString *workDir, QStringList *args, QString *error = 0);
    /** Mode of the server of the model that is running now: "cpu", "gpu" or empty. */
    QString runningMode(const QString &modelId) const;

    /** Makes the server of the model answer; starts it when needed. */
    bool ensureRunning(const QString &modelId, QString *error = 0);
    /**
     * The same without waiting: returns true only when the server answers now,
     * starts a missing one and returns false at once. For background work whose
     * caller must not be blocked (autocomplete).
     */
    bool ensureRunningAsync(const QString &modelId, QString *error = 0);
    /** Resets the idle timer of the model server. */
    void touch(const QString &modelId);
    /**
     * A request to the server has started: the server is busy and is never taken
     * for idle while the request runs (generation is work, not idleness).
     */
    void beginRequest(const QString &modelId);
    /** The request has finished; the idle time counts from this moment. */
    void endRequest(const QString &modelId);
    /** Requests in flight to the server. */
    int  activeRequests(const QString &modelId) const;
    /** Free physical memory reported by the OS, MB (-1 when unknown). */
    static qint64 freeMemoryMb();
    /** http://127.0.0.1:<port>/v1 */
    QString baseUrl(const QString &modelId) const;
    bool running(const QString &modelId) const;
    void stop(const QString &modelId, bool quiet = false);
    void stopAll();

    /** Log of the most recent server start of the model. */
    QString logPath(const QString &modelId) const;

signals:
    void serverStateChanged(QString modelId, bool running);
    /** A message for the user: the model was started on the CPU instead of the GPU. */
    void notice(QString text);

private slots:
    void sltIdleCheck();

private:
    LocalServer(QObject *parent = 0);
    bool endpointOk(int port, int timeoutMs = 1500) const;
    bool portBusy(int port) const;
    bool waitForServer(int port, int timeoutMs);
    struct LaunchPlan
    {
        LaunchPlan() : gpu(false) {}
        bool        gpu;
        QString     kind;
        QString     binary;
        QString     workDir;
        QStringList args;
    };
    /** Arguments of the server: the model and the port plus -ngl for the GPU. */
    QStringList serverArgs(const LocalModel &entry, bool gpu) const;
    /** Starts the plan and waits for the endpoint. 0 when the start failed. */
    QProcess *spawnAndWait(const LaunchPlan &plan, const LocalModel &entry,
                           bool wait, QString *error);
    void notify(const QString &text);
    /** Tells the user why a model runs on the CPU when a GPU was asked for. */
    void explainCpu(const LocalModel &entry);
    /**
     * Checks the free memory against minRamMb of the model plus a margin. When
     * there is not enough, stops the least recently used idle servers one by one
     * and checks again. Returns false with a readable message when even that is
     * not enough.
     */
    bool ensureMemory(const LocalModel &entry, QString *error);

    struct Entry
    {
        Entry() : process(0), lastUsed(0), active(0) {}
        QProcess *process;
        qint64    lastUsed;   // ms since epoch of the last request or its end
        int       active;     // requests in flight right now
        QString   mode;       // "cpu" or "gpu": how this server was started
    };

    QHash<QString, Entry> _servers;
    QSet<QString>         _gpuBroken;   // the GPU build failed to start for this model
    QTimer               *_idleTimer;
    bool                  _stopping;
    qint64                _idleLimitMs;
    int                   _idleCheckMs;
    int                   _ramMarginMb;
};

#endif // LOCALSERVER_H
