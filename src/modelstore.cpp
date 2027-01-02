#include "modelstore.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QSettings>
#include <QStandardPaths>
#include <QTimer>
#include <QUrl>
#include <QtGlobal>

//----------------------------------------------

ModelStore *ModelStore::instance()
{
    static ModelStore *store = 0;
    if (!store)
        store = new ModelStore();
    return store;
}

//----------------------------------------------

ModelStore::ModelStore(QObject *parent)
    : QObject(parent)
    , _net(0)
{
    loadCatalog();
}

//----------------------------------------------

QString ModelStore::catalogPath() const
{
    // The program reads its configuration from <app dir>/config, where the build
    // and the packages put the contents of assets/defaults. The source tree copy is
    // the fallback for a run straight from the build folder.
    const QString config = QDir::cleanPath(QCoreApplication::applicationDirPath()
                                           + QString::fromUtf8("/config/models.ini"));
    if (QFile::exists(config))
        return config;
    const QString source = QDir::cleanPath(QCoreApplication::applicationDirPath()
                                           + QString::fromUtf8("/../assets/defaults/models.ini"));
    if (QFile::exists(source))
        return source;
    const QString root = QDir::cleanPath(QCoreApplication::applicationDirPath()
                                         + QString::fromUtf8("/../../assets/defaults/models.ini"));
    if (QFile::exists(root))
        return root;
    return config;
}

//----------------------------------------------

void ModelStore::loadCatalog()
{
    _models.clear();
    const QString path = catalogPath();
    if (!QFile::exists(path))
    {
        qWarning("Unique: the local model catalog is missing: %s", qPrintable(path));
        return;
    }
    // QSettings strips the quotes of a JSON value of the ini file:
    // extraBody={"chat_template_kwargs":{"enable_thinking":false}} came back as
    // {chat_template_kwargs:{enable_thinking:false}} and was no JSON any more, so
    // the reasoning switch of a Qwen model was silently dropped. Such fields are
    // read from the text of the file instead.
    QHash<QString, QString> rawExtra;
    {
        QFile raw(path);
        if (raw.open(QIODevice::ReadOnly | QIODevice::Text))
        {
            QTextStream in(&raw);
            in.setCodec("UTF-8");
            QString section;
            while (!in.atEnd())
            {
                const QString line = in.readLine().trimmed();
                if (line.startsWith(QChar('[')) && line.endsWith(QChar(']')))
                {
                    section = line.mid(1, line.size() - 2).trimmed();
                    continue;
                }
                const int eq = line.indexOf(QChar('='));
                if (eq <= 0 || section.isEmpty())
                    continue;
                if (line.left(eq).trimmed() == QString::fromUtf8("extraBody"))
                    rawExtra.insert(section, line.mid(eq + 1).trimmed());
            }
        }
    }
    QSettings ini(path, QSettings::IniFormat);
    ini.setIniCodec("UTF-8");
    const QStringList sections = ini.childGroups();
    for (int i = 0; i < sections.size(); ++i)
    {
        const QString id = sections.at(i).trimmed();
        if (id.isEmpty())
            continue;
        ini.beginGroup(id);
        LocalModel entry;
        entry.id = id;
        entry.name = ini.value(QString::fromUtf8("name")).toString().trimmed();
        entry.vendor = ini.value(QString::fromUtf8("vendor")).toString().trimmed();
        entry.file = ini.value(QString::fromUtf8("file")).toString().trimmed();
        entry.url = ini.value(QString::fromUtf8("url")).toString().trimmed();
        entry.sha256 = ini.value(QString::fromUtf8("sha256")).toString().trimmed().toLower();
        entry.alias = ini.value(QString::fromUtf8("alias")).toString().trimmed();
        entry.license = ini.value(QString::fromUtf8("license")).toString().trimmed();
        entry.licenseUrl = ini.value(QString::fromUtf8("licenseUrl")).toString().trimmed();
        entry.extraBody = ini.value(QString::fromUtf8("extraBody")).toString().trimmed();
        if (rawExtra.contains(id))
            entry.extraBody = rawExtra.value(id);
        entry.toolMode = ini.value(QString::fromUtf8("tools"), QString::fromUtf8("native"))
                             .toString().trimmed().toLower();
        entry.size = ini.value(QString::fromUtf8("size"), 0).toLongLong();
        entry.ctx = ini.value(QString::fromUtf8("ctx"), 32768).toInt();
        entry.port = ini.value(QString::fromUtf8("port"), 0).toInt();
        entry.minRamMb = ini.value(QString::fromUtf8("minRamMb"), 0).toInt();
        ini.endGroup();
        if (entry.file.isEmpty() || entry.url.isEmpty())
        {
            qWarning("Unique: model section %s is incomplete and skipped", qPrintable(id));
            continue;
        }
        if (entry.name.isEmpty())
            entry.name = id;
        if (entry.alias.isEmpty())
            entry.alias = id;
        _models.append(entry);
    }
    qWarning("Unique: local model catalog %s holds %d model(s)",
             qPrintable(path), _models.size());
}

//----------------------------------------------

LocalModel ModelStore::model(const QString &id) const
{
    for (int i = 0; i < _models.size(); ++i)
    {
        if (_models.at(i).id == id)
            return _models.at(i);
    }
    return LocalModel();
}

bool ModelStore::hasModel(const QString &id) const
{
    return !model(id).id.isEmpty();
}

//----------------------------------------------

QString ModelStore::modelsDir() const
{
    QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty())
        base = QDir::homePath() + QString::fromUtf8("/.unique");
    // AppDataLocation is <app data>/Unique/Unique, the rest of the program keeps
    // its settings and chats there too.
    return QDir::cleanPath(base + QString::fromUtf8("/models"));
}

QString ModelStore::modelDir(const QString &id) const
{
    return QDir::cleanPath(modelsDir() + QString::fromUtf8("/") + id);
}

QString ModelStore::weightsPath(const QString &id) const
{
    const LocalModel entry = model(id);
    if (entry.file.isEmpty())
        return QString();
    return QDir::cleanPath(modelDir(id) + QString::fromUtf8("/") + entry.file);
}

QString ModelStore::installedLicensePath(const QString &id) const
{
    return QDir::cleanPath(modelDir(id) + QString::fromUtf8("/LICENSE.txt"));
}

//----------------------------------------------

QString ModelStore::licenseText(const QString &id, QString *error) const
{
    const QString config = QDir::cleanPath(QCoreApplication::applicationDirPath()
                                           + QString::fromUtf8("/config/licenses/") + id + ".txt");
    const QString source = QDir::cleanPath(QCoreApplication::applicationDirPath()
                                           + QString::fromUtf8("/../assets/defaults/licenses/") + id + ".txt");
    const QString root = QDir::cleanPath(QCoreApplication::applicationDirPath()
                                         + QString::fromUtf8("/../../assets/defaults/licenses/") + id + ".txt");
    const QStringList candidates = QStringList() << config << source << root;
    for (int i = 0; i < candidates.size(); ++i)
    {
        QFile file(candidates.at(i));
        if (file.exists() && file.open(QIODevice::ReadOnly))
        {
            const QString text = QString::fromUtf8(file.readAll());
            file.close();
            return text;
        }
    }
    if (error)
        *error = tr("The license text of the model %1 is missing (looked in config/licenses).")
                     .arg(id);
    return QString();
}

bool ModelStore::readInstalledLicense(const QString &id, QString *text, QString *error) const
{
    QFile file(installedLicensePath(id));
    if (!file.exists() || !file.open(QIODevice::ReadOnly))
    {
        if (error)
            *error = tr("The model is not downloaded yet.");
        return false;
    }
    if (text)
        *text = QString::fromUtf8(file.readAll());
    file.close();
    return true;
}

//----------------------------------------------

bool ModelStore::installed(const QString &id) const
{
    const QString path = weightsPath(id);
    if (path.isEmpty())
        return false;
    QFileInfo info(path);
    if (!info.exists() || !info.isFile())
        return false;
    const LocalModel entry = model(id);
    return entry.size <= 0 || info.size() == entry.size;
}

//----------------------------------------------

bool ModelStore::downloading(const QString &id) const
{
    return _replies.contains(id);
}

int ModelStore::progress(const QString &id) const
{
    if (_replies.contains(id))
        return _percent.value(id, 0);
    return -1;
}

//----------------------------------------------

QString ModelStore::formatError(const QString &text) const
{
    return text.trimmed();
}

//----------------------------------------------

bool ModelStore::download(const QString &id, QString *error)
{
    const LocalModel entry = model(id);
    if (entry.id.isEmpty())
    {
        if (error)
            *error = tr("Unknown local model: %1").arg(id);
        return false;
    }
    if (downloading(id))
    {
        if (error)
            *error = tr("The model %1 is already being downloaded.").arg(entry.name);
        return false;
    }
    if (installed(id))
    {
        if (error)
            *error = tr("The model %1 is already downloaded.").arg(entry.name);
        return false;
    }
    if (!QDir().mkpath(modelDir(id)))
    {
        if (error)
            *error = tr("Cannot create the model folder: %1").arg(modelDir(id));
        return false;
    }
    _lastError.clear();
    _percent.insert(id, 0);
    _received.insert(id, 0);
    startDownload(entry);
    emit downloadStarted(id);
    return true;
}

//----------------------------------------------

void ModelStore::startDownload(const LocalModel &entry)
{
    if (!_net)
        _net = new QNetworkAccessManager(this);

    const QString finalPath = weightsPath(entry.id);
    const QString partPath = finalPath + QString::fromUtf8(".part");

    // Resume: ask only for the rest of the file.
    QFile part(partPath);
    qint64 have = 0;
    if (part.exists() && part.open(QIODevice::ReadOnly))
    {
        have = part.size();
        part.close();
    }
    if (have > 0 && entry.size > 0 && have > entry.size)
    {
        QFile::remove(partPath);
        have = 0;
    }

    QNetworkRequest request(QUrl(entry.url));
    // Hugging Face answers with a 302 to its CDN: without this the transfer
    // stops at the first redirect and the model never downloads.
    request.setAttribute(QNetworkRequest::FollowRedirectsAttribute, true);
    request.setHeader(QNetworkRequest::UserAgentHeader,
                      QString::fromUtf8("Unique/%1").arg(QCoreApplication::applicationVersion()));
    request.setRawHeader("Accept", "application/octet-stream");
    if (have > 0)
        request.setRawHeader("Range", QByteArray("bytes=") + QByteArray::number(have) + "-");

    QNetworkReply *reply = _net->get(request);
    _replies.insert(entry.id, reply);
    _received.insert(entry.id, have);
    _written.insert(entry.id, false);

    connect(reply, SIGNAL(readyRead()), this, SLOT(sltReadyRead()));
    connect(reply, SIGNAL(finished()), this, SLOT(sltFinished()));
    connect(reply, SIGNAL(error(QNetworkReply::NetworkError)),
            this, SLOT(sltError(QNetworkReply::NetworkError)));
    qWarning("Unique: model %s download started (%s, %lld bytes, already %lld)",
             qPrintable(entry.id), qPrintable(entry.url), (long long)entry.size,
             (long long)have);
}

//----------------------------------------------

void ModelStore::sltReadyRead()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;
    const QString id = _replies.key(reply);
    if (id.isEmpty())
        return;
    const LocalModel entry = model(id);
    const QString partPath = weightsPath(id) + QString::fromUtf8(".part");

    // The first chunk of a fresh transfer replaces an old part file; every
    // following chunk is appended. Without this each chunk cut the file back to
    // its own size and the download could never finish.
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    QFile part(partPath);
    const bool firstChunk = !_written.value(id, false);
    QIODevice::OpenMode mode = QIODevice::Append;
    if (firstChunk && status != 206)
        mode = QIODevice::WriteOnly;
    if (!part.open(mode))
        return;
    const QByteArray chunk = reply->readAll();
    part.write(chunk);
    part.close();
    _written.insert(id, true);

    const qint64 have = QFileInfo(partPath).size();
    _received.insert(id, have);
    int percent = 0;
    if (entry.size > 0)
        percent = int(qBound<qint64>(0, have * 100 / entry.size, 100));
    if (percent != _percent.value(id, -1))
    {
        _percent.insert(id, percent);
        emit progressChanged(id, percent);
    }
}

//----------------------------------------------

void ModelStore::sltError(QNetworkReply::NetworkError code)
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply || code == QNetworkReply::NoError)
        return;
    _lastError = reply->errorString();
}

//----------------------------------------------

void ModelStore::sltFinished()
{
    QNetworkReply *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply)
        return;
    const QString id = _replies.key(reply);
    if (id.isEmpty())
    {
        reply->deleteLater();
        return;
    }
    _replies.remove(id);
    _written.remove(id);
    const LocalModel entry = model(id);
    const QString finalPath = weightsPath(id);
    const QString partPath = finalPath + QString::fromUtf8(".part");
    const int status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
    QString failure;
    if (reply->error() != QNetworkReply::NoError)
        failure = reply->errorString();
    else if (status != 200 && status != 206)
        failure = tr("the server answered with status %1").arg(status);
    reply->deleteLater();

    if (failure.isEmpty())
    {
        // Verify the size and the hash before the file takes its final name.
        QFile part(partPath);
        const qint64 have = part.size();
        if (entry.size > 0 && have != entry.size)
        {
            failure = tr("the file is %1 bytes, expected %2").arg(have).arg(entry.size);
        }
        else if (!entry.sha256.isEmpty())
        {
            if (!part.open(QIODevice::ReadOnly))
                failure = tr("cannot read %1").arg(partPath);
            else
            {
                QCryptographicHash hash(QCryptographicHash::Sha256);
                if (!hash.addData(&part))
                    failure = tr("cannot hash %1").arg(partPath);
                part.close();
                const QString got = QString::fromLatin1(hash.result().toHex());
                if (got != entry.sha256)
                {
                    failure = tr("sha256 mismatch: got %1, expected %2")
                                  .arg(got, entry.sha256);
                    QFile::remove(partPath);
                }
            }
        }
    }

    if (failure.isEmpty())
    {
        QFile::remove(finalPath);
        if (!QFile::rename(partPath, finalPath))
            failure = tr("cannot rename %1 to %2").arg(partPath, finalPath);
    }

    if (failure.isEmpty())
    {
        // The license text travels with the weights.
        QString text = licenseText(id);
        if (!text.isEmpty())
        {
            QFile license(installedLicensePath(id));
            if (license.open(QIODevice::WriteOnly | QIODevice::Truncate))
            {
                license.write(text.toUtf8());
                license.close();
            }
        }
    }

    _percent.insert(id, -1);
    if (!failure.isEmpty())
    {
        qWarning("Unique: model %s download failed: %s", qPrintable(id), qPrintable(failure));
        emit downloadFinished(id, false, failure);
        return;
    }
    qWarning("Unique: model %s downloaded and verified (%lld bytes)",
             qPrintable(id), (long long)QFileInfo(finalPath).size());
    emit progressChanged(id, 100);
    emit installedChanged(id);
    emit downloadFinished(id, true, QString());
}

//----------------------------------------------

void ModelStore::cancelDownload(const QString &id)
{
    QNetworkReply *reply = _replies.take(id);
    if (reply)
        reply->abort();
    _written.remove(id);
    _percent.insert(id, -1);
    _received.remove(id);
    // The part file stays: the next download resumes from it. The page watches
    // progressChanged and the -1 turns the button back into "Download".
    qWarning("Unique: model %s download cancelled", qPrintable(id));
    emit progressChanged(id, -1);
}

//----------------------------------------------

bool ModelStore::removeModel(const QString &id, QString *error)
{
    if (downloading(id))
    {
        if (error)
            *error = tr("The model %1 is still being downloaded.").arg(id);
        return false;
    }
    const QString dir = modelDir(id);
    QDir folder(dir);
    if (!folder.exists())
    {
        if (error)
            *error = tr("The model %1 is not downloaded.").arg(id);
        return false;
    }
    if (!folder.removeRecursively())
    {
        if (error)
            *error = tr("Cannot remove the model folder: %1").arg(dir);
        return false;
    }
    qWarning("Unique: model %s removed (%s)", qPrintable(id), qPrintable(dir));
    emit installedChanged(id);
    return true;
}
