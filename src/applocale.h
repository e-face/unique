#ifndef APPLOCALE_H
#define APPLOCALE_H

//----------------------------------------------
#include <QHash>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QTranslator>

//----------------------------------------------

/**
 * @brief Localization: Qt translations (.qm) for the interface, config/model/<key>.txt for
 * the hidden prompt context.
 *
 * The source strings compiled into the code are English. Russian and Chinese
 * come from strings/<lang>/unique.qm, installed as a QTranslator, so tr() is
 * the only mechanism the interface uses. The model prompts are one common
 * English set in config/model (bundled as config/model).
 */
class AppLocale : public QObject
{
    Q_OBJECT
public:
    static AppLocale *instance();
    static QString stringsRoot();

    QStringList availableLanguages() const;
    QString language() const;
    QString languageDisplayName(QString code) const;
    bool setLanguage(QString code);
    /**
     * @brief Translates a data string (a theme name, a server label) through the
     * installed translator. Returns the source unchanged when no entry exists.
     */
    QString sourceText(const QString &source) const;
    QString model(const QString &key, const QString &fallback = QString()) const;
    /**
     * @brief Localized text of a tool or of one of its parameters.
     *        Key: tool.<id>[.<kind>][.<name>], for example tool.run_command.description
     *        or tool.run_command.param.timeout_sec. The English source stays in the
     *        code, so only languages that have translated the key need a file and a
     *        missing file is silent.
     */
    QString toolText(const QString &toolId, const QString &kind,
                     const QString &name, const QString &source) const;
    void reload();

signals:
    void languageChanged(const QString &code);

private:
    explicit AppLocale(QObject *parent = 0);
    QString langDir(QString code) const;
    void loadModelFiles(const QString &dir, QHash<QString, QString> *target);
    void loadQtTranslator(const QString &dir);
    static QString normalizeLanguageCode(QString code);

    QString                 _language;
    QHash<QString, QString> _model;
    QTranslator             _qtTranslator;
    bool                    _qtInstalled;
    /** Strings of Qt itself (dialogs): strings/<lang>/qt.qm. */
    QTranslator             _qtLibraryTranslator;
    bool                    _qtLibraryInstalled;
};

//----------------------------------------------

inline QString LM(const char *key)
{
    return AppLocale::instance()->model(QString::fromUtf8(key));
}

#endif // APPLOCALE_H
