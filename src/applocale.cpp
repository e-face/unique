#include "applocale.h"
//----------------------------------------------
#include "appsettings.h"
//----------------------------------------------
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

//----------------------------------------------

static const char *kKnownLanguages[] = { "en", "ru", "zh" };

//----------------------------------------------

AppLocale::AppLocale(QObject *parent)
    : QObject(parent)
    , _language(QString::fromUtf8("en"))
    , _qtInstalled(false)
{
}

//----------------------------------------------

AppLocale *AppLocale::instance()
{
    static AppLocale *locale = 0;
    if (!locale)
        locale = new AppLocale(QCoreApplication::instance());
    return locale;
}

//----------------------------------------------

QString AppLocale::stringsRoot()
{
    return AppSettings::bundledConfigDir() + QString::fromUtf8("/strings");
}

//----------------------------------------------

QString AppLocale::normalizeLanguageCode(QString code)
{
    code = code.trimmed().toLower();
    if (code == QString::fromUtf8("zh-cn") || code == QString::fromUtf8("zh_tw"))
        code = QString::fromUtf8("zh");
    if (code.isEmpty())
        code = QString::fromUtf8("en");
    return code;
}

//----------------------------------------------

QString AppLocale::langDir(QString code) const
{
    return stringsRoot() + QChar('/') + normalizeLanguageCode(code);
}

//----------------------------------------------

QStringList AppLocale::availableLanguages() const
{
    QStringList codes;
    for (int i = 0; i < 3; ++i)
        codes.append(QString::fromUtf8(kKnownLanguages[i]));
    QDir root(stringsRoot());
    if (root.exists())
    {
        const QStringList entries = root.entryList(QDir::Dirs | QDir::NoDotAndDotDot);
        foreach (const QString &entry, entries)
        {
            const QString norm = normalizeLanguageCode(entry);
            if (!codes.contains(norm))
                codes.append(norm);
        }
    }
    return codes;
}

//----------------------------------------------

QString AppLocale::language() const
{
    return _language;
}

//----------------------------------------------

QString AppLocale::languageDisplayName(QString code) const
{
    code = normalizeLanguageCode(code);
    if (code == QString::fromUtf8("ru"))
        return QString::fromUtf8("\xD0\xA0\xD1\x83\xD1\x81\xD1\x81\xD0\xBA\xD0\xB8\xD0\xB9");
    if (code == QString::fromUtf8("en"))
        return QString::fromUtf8("English");
    if (code == QString::fromUtf8("zh"))
        return QString::fromUtf8("\xE4\xB8\xAD\xE6\x96\x87");
    return code;
}

//----------------------------------------------

void AppLocale::loadModelFiles(const QString &dir, QHash<QString, QString> *target)
{
    if (!target)
        return;
    target->clear();
    const QString modelDir = dir + QString::fromUtf8("/model");
    QDir folder(modelDir);
    if (!folder.exists())
        return;
    const QStringList files = folder.entryList(QStringList() << QString::fromUtf8("*.txt"),
                                               QDir::Files);
    foreach (const QString &fileName, files)
    {
        QFile file(modelDir + QChar('/') + fileName);
        if (!file.open(QIODevice::ReadOnly))
            continue;
        const QString body = QString::fromUtf8(file.readAll()).trimmed();
        const QString key = QFileInfo(fileName).completeBaseName();
        if (!key.isEmpty() && !body.isEmpty())
            target->insert(key, body);
    }
}

//----------------------------------------------

QString AppLocale::sourceText(const QString &source) const
{
    if (source.isEmpty())
        return source;
    // The legacy translator maps a Russian source string to the current
    // language; it is what tr() goes through, so data strings use it too.
    const QByteArray utf8 = source.toUtf8();
    const QString out = QCoreApplication::translate("AppLocale", utf8.constData());
    return out.isEmpty() ? source : out;
}

//----------------------------------------------

void AppLocale::loadQtTranslator(const QString &dir)
{
    QCoreApplication *app = QCoreApplication::instance();
    if (!app)
        return;
    if (_qtInstalled)
    {
        app->removeTranslator(&_qtTranslator);
        _qtInstalled = false;
    }
    if (_qtLibraryInstalled)
    {
        app->removeTranslator(&_qtLibraryTranslator);
        _qtLibraryInstalled = false;
    }
    // English is the source language: its literals need no .qm file.
    if (normalizeLanguageCode(_language) == QString::fromUtf8("en"))
        return;
    const QString path = dir + QString::fromUtf8("/unique.qm");
    if (!QFileInfo::exists(path))
        return;
    if (_qtTranslator.load(path))
    {
        app->installTranslator(&_qtTranslator);
        _qtInstalled = true;
    }
    // Qt's own strings (file dialogs, message boxes, standard buttons) live in a
    // separate catalogue. Installed after ours, so our texts win where both have
    // a translation for the same context.
    const QString libraryPath = dir + QString::fromUtf8("/qt.qm");
    if (QFileInfo::exists(libraryPath) && _qtLibraryTranslator.load(libraryPath))
    {
        app->installTranslator(&_qtLibraryTranslator);
        _qtLibraryInstalled = true;
    }
}

//----------------------------------------------

void AppLocale::reload()
{
    const QString dir = langDir(_language);
    // The hidden model layer is always English: it is instruction text for the
    // model, and English costs about half the tokens of Russian. The answer
    // language stays the user's, so nothing user-visible changes.
    loadModelFiles(stringsRoot() + QString::fromUtf8("/en"), &_model);
    _modelFallback.clear();
    loadQtTranslator(dir);
}

//----------------------------------------------

bool AppLocale::setLanguage(QString code)
{
    code = normalizeLanguageCode(code);
    QStringList codes = availableLanguages();
    if (!codes.contains(code))
        code = QString::fromUtf8("en");
    const bool changed = (code != _language);
    _language = code;
    reload();
    AppSettings::instance()->persistUiLanguage(code);
    if (changed)
        emit languageChanged(code);
    return true;
}

//----------------------------------------------

QString AppLocale::toolText(const QString &toolId, const QString &kind,
                            const QString &name, const QString &source) const
{
    if (toolId.isEmpty() || source.isEmpty())
        return source;
    QString key = QString::fromUtf8("tool.") + toolId;
    if (!kind.isEmpty())
        key += QLatin1Char('.') + kind;
    if (!name.isEmpty())
        key += QLatin1Char('.') + name;
    const QHash<QString, QString>::const_iterator it = _model.constFind(key);
    if (it != _model.constEnd() && !it.value().isEmpty())
        return it.value();
    // The English source is compiled in, so a missing key is not an error and
    // is not reported: every untranslated tool simply keeps its source text.
    return source;
}

//----------------------------------------------

QString AppLocale::model(const QString &key, const QString &fallback) const
{
    const QHash<QString, QString>::const_iterator it = _model.constFind(key);
    if (it != _model.constEnd() && !it.value().isEmpty())
        return it.value();
    const QHash<QString, QString>::const_iterator spare = _modelFallback.constFind(key);
    if (spare != _modelFallback.constEnd() && !spare.value().isEmpty())
    {
        qWarning("AppLocale: model key \"%s\" is missing for \"%s\"; the English text is used",
                 qPrintable(key), qPrintable(_language));
        return spare.value();
    }
    qWarning("AppLocale: model key \"%s\" is missing for \"%s\" and for \"en\"; "
             "the text built into the code is used",
             qPrintable(key), qPrintable(_language));
    return fallback;
}
