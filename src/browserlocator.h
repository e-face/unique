#ifndef BROWSERLOCATOR_H
#define BROWSERLOCATOR_H

#include <QString>
#include <QStringList>

//----------------------------------------------

/**
 * @brief Finds a Chromium-based browser that speaks the DevTools protocol.
 *
 * Order: the browser/path setting, the UNIQUE_BROWSER environment variable,
 * then the usual install folders of Chrome, Edge, Chromium, Brave, Vivaldi,
 * Opera and Yandex Browser. The family tells the caller which browser was
 * found; an empty path with a filled checked list is a failure.
 */
class BrowserLocator
{
public:
    struct Found
    {
        QString     path;
        QString     family;
        QString     settingsPath;
        QStringList checked;

        bool    ok() const { return !path.isEmpty(); }
        QString errorText() const;
    };

    /// Look for a browser: setting, environment, standard folders.
    static Found locate();

    /// Every standard path that was catalogued, whether it exists or not.
    static QStringList candidates();

private:
    static QString familyOf(const QString &executable);
};

#endif // BROWSERLOCATOR_H
