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
 * @brief tr() translation: the key is the original Russian string from the sources.
 * A line "Context<TAB>source" is preferred when translate() is called with that context.
 */
class IniSourceTranslator : public QTranslator
{
    Q_OBJECT
public:
    void setMap(const QHash<QString, QString> &map);
    virtual bool isEmpty() const;
    virtual QString translate(const char *context, const char *sourceText,
                              const char *disambiguation, int n) const;

private:
    QHash<QString, QString> _map;
};

//----------------------------------------------

/**
 * @brief Localization of the GUI (gui.ini) and model prompt texts.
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
    QString text(const QString &key, const QString &fallback = QString()) const;
    /**
     * @brief Translates a data string (a theme name, a server label) through the
     * same gui_by_source map that tr() uses. Returns the source unchanged when
     * no pair exists.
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
    void loadGuiIni(const QString &dir, QHash<QString, QString> *target = 0);
    void loadModelFiles(const QString &dir, QHash<QString, QString> *target);
    void loadLegacyTranslator(const QString &dir);
    void installLegacyTranslator();
    static QString normalizeLanguageCode(QString code);

    QString                 _language;
    QHash<QString, QString> _gui;
    QHash<QString, QString> _model;
    QHash<QString, QString> _modelFallback;
    QHash<QString, QString>  _guiFallback;
    IniSourceTranslator     _legacyTranslator;
    bool                    _legacyInstalled;
};

//----------------------------------------------

inline QString L(const char *key)
{
    return AppLocale::instance()->text(QString::fromUtf8(key));
}

inline QString LM(const char *key)
{
    return AppLocale::instance()->model(QString::fromUtf8(key));
}

#endif // APPLOCALE_H
