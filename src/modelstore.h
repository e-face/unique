#ifndef MODELSTORE_H
#define MODELSTORE_H

#include <QObject>
#include <QHash>
#include <QList>
#include <QNetworkReply>
#include <QString>

class QNetworkAccessManager;

/**
 * @brief One local model from the catalog (assets/defaults/models.ini).
 */
struct LocalModel
{
    LocalModel()
        : size(0)
        , ctx(32768)
        , port(8083)
        , minRamMb(0)
    {
    }

    QString id;          // section name, for example lfm2.5-230m
    QString name;        // human title shown in the interface
    QString vendor;      // who publishes the weights (license attribution)
    QString file;        // file name of the GGUF inside the model folder
    QString url;         // direct download address
    QString sha256;      // sha256 of the finished file, lower case hex
    QString alias;       // name the llama.cpp server reports
    QString license;     // title of the license text
    QString licenseUrl;  // where the license lives
    QString extraBody;   // JSON object merged into each request of the profile
    QString toolMode;    // "native" (tools array of the request) or "text" (schema in the prompt)
    qint64  size;        // bytes, from the provider API
    int     ctx;         // context window given to the server
    int     port;        // llama.cpp server port of this model
    int     minRamMb;    // recommended free memory
};

/**
 * @brief Catalog of the local models and the store of their weights.
 *
 * The catalog is read once from config/models.ini (the copy of
 * assets/defaults/models.ini). Weights of different models live in
 * <app data>/models/<id>/<file>; a download writes <file>.part first, checks the
 * sha256 and only then renames the file, so a broken transfer never looks installed.
 */
class ModelStore : public QObject
{
    Q_OBJECT
public:
    static ModelStore *instance();

    /** Catalog in the order of the ini file. */
    QList<LocalModel> models() const { return _models; }
    LocalModel model(const QString &id) const;
    bool hasModel(const QString &id) const;

    /** %APPDATA%/Unique/Unique/models (QStandardPaths, like the other data). */
    QString modelsDir() const;
    QString modelDir(const QString &id) const;
    QString weightsPath(const QString &id) const;
    /** Where the license text of the installed model is kept. */
    QString installedLicensePath(const QString &id) const;
    /** License text that ships with the program (config/licenses/<id>.txt). */
    QString licenseText(const QString &id, QString *error = 0) const;
    /** License text placed next to the weights after the download. */
    bool readInstalledLicense(const QString &id, QString *text, QString *error = 0) const;

    bool installed(const QString &id) const;

    /** True while a download of this model runs. */
    bool downloading(const QString &id) const;
    /** 0..100, or -1 when nothing is being downloaded. */
    int  progress(const QString &id) const;

    /** Starts the download. Returns false and sets error when it cannot start. */
    bool download(const QString &id, QString *error = 0);
    void cancelDownload(const QString &id);
    /** Removes the weights and the license of a model. */
    bool removeModel(const QString &id, QString *error = 0);

signals:
    void downloadStarted(QString id);
    void progressChanged(QString id, int percent);
    void downloadFinished(QString id, bool ok, QString error);
    void installedChanged(QString id);

private slots:
    void sltReadyRead();
    void sltFinished();
    void sltError(QNetworkReply::NetworkError code);

private:
    ModelStore(QObject *parent = 0);
    void loadCatalog();
    QString catalogPath() const;
    void startDownload(const LocalModel &entry);
    QString formatError(const QString &text) const;

    QList<LocalModel>             _models;
    QNetworkAccessManager        *_net;
    QHash<QString, QNetworkReply *> _replies;
    QHash<QString, qint64>         _received;
    QHash<QString, bool>           _written;   // a chunk of the reply is on disk
    QHash<QString, int>            _percent;
    QString                        _lastError;
};

#endif // MODELSTORE_H
