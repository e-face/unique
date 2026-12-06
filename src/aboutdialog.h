#ifndef ABOUTDIALOG_H
#define ABOUTDIALOG_H

#include <QDateTime>
#include <QDialog>

class QLabel;
class QPushButton;
class QTimer;
class UpdateChecker;

//----------------------------------------------

/**
 * @brief About window: big icon, product name, version, build date, two
 *        buttons and a copyright line.
 *
 * The window frame, its buttons and the drag come from WindowChrome, exactly
 * as in every other dialog of the application. Texts come from gui.ini
 * (keys about.*), the version from appversion.h, the build date from the
 * compiler timestamp.
 */
class AboutDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AboutDialog(QWidget *parent = 0);
    ~AboutDialog();

private slots:
    void sltCopyVersionInfo();
    void sltRestoreCopyLabel();
    void sltCheckUpdates();
    void sltPollUpdates();
    void refreshStrings();

protected:
    void showEvent(QShowEvent *event);

private:
    static QDateTime buildDateTime();
    QString buildDateText() const;
    QString versionInfoText() const;
    void applyTheme();

    QLabel        *_icon;
    QLabel        *_name;
    QLabel        *_version;
    QLabel        *_built;
    QLabel        *_footer;
    QPushButton   *_updateButton;
    QPushButton   *_copyButton;
    UpdateChecker *_checker;
    QTimer        *_poll;
};

#endif // ABOUTDIALOG_H
