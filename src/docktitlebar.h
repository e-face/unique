#ifndef DOCKTITLEBAR_H
#define DOCKTITLEBAR_H

#include <QColor>
#include <QWidget>

class QDockWidget;
class QEvent;
class QLabel;
class QPushButton;
class QVBoxLayout;

//----------------------------------------------

/**
 * @brief Shared content host of every dock: same padding, radius and border.
 */
class DockContentHost : public QWidget
{
public:
    explicit DockContentHost(QWidget *parent = 0);
    QVBoxLayout *contentLayout() const;
    void applyTheme(const QString &panel, const QString &border);

private:
    QVBoxLayout *_layout;
};

//----------------------------------------------

namespace DockPanel
{
enum { FrameMargin = 2, ContentPadding = 8, ContentSpacing = 6 };
/** One outer frame for every dock: margins from the window edge. */
void configureFrame(QDockWidget *dock);
}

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
    /** Show the list of the other panels of the dock stack. */
    void setListEnabled(bool enabled);
    bool listEnabled() const;
    QPoint panelsMenuAnchor() const;
    void retranslateUi();

signals:
    void helpRequested();
    void panelsRequested();

protected:
    virtual QSize sizeHint() const;
    virtual QSize minimumSizeHint() const;
    virtual bool eventFilter(QObject *watched, QEvent *event);

private:
    void updateButtonIcons();

    QLabel      *_label;
    QPushButton *_list;
    QPushButton *_help;
    QColor       _textColor;
    QColor       _accentColor;
    QColor       _borderColor;
    bool         _listHovered;
    bool         _helpHovered;
};

#endif // DOCKTITLEBAR_H
