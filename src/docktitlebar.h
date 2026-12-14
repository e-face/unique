#ifndef DOCKTITLEBAR_H
#define DOCKTITLEBAR_H

#include <QWidget>

class QLabel;
class QPushButton;

//----------------------------------------------

/**
 * @brief Flat dock title in the style of the rest of the UI, instead of the native title bar.
 */
class DockTitleBar : public QWidget
{
    Q_OBJECT
public:
    explicit DockTitleBar(QString title, QWidget *parent = 0);

    void setTitle(QString title);
    void applyTheme(QString panel, QString text, QString border, QString muted);
    /** Show a "?" button that asks for the help of this panel. */
    void setHelpEnabled(bool enabled);
    bool helpEnabled() const;

signals:
    void helpRequested();

protected:
    virtual QSize sizeHint() const;
    virtual QSize minimumSizeHint() const;

private:
    QLabel      *_label;
    QPushButton *_help;
};

#endif // DOCKTITLEBAR_H
