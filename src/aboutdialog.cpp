#include "aboutdialog.h"
//----------------------------------------------
#include "appicons.h"
#include "applocale.h"
#include "appsettings.h"
#include "appversion.h"
#include "updatechecker.h"
//----------------------------------------------
#include <QApplication>
#include <QClipboard>
#include <QDate>
#include <QFont>
#include <QHBoxLayout>
#include <QLabel>
#include <QLocale>
#include <QPushButton>
#include <QShowEvent>
#include <QSysInfo>
#include <QTimer>
#include <QVBoxLayout>

//----------------------------------------------

static QString aboutText(const char *key, const char *fallback)
{
    Q_UNUSED(key);
    // gui.ini is gone: the compiled literal is the source text and the installed
    // .qm translation is applied here.
    return QCoreApplication::translate("AboutDialog", fallback);
}

//----------------------------------------------

AboutDialog::AboutDialog(QWidget *parent)
    : QDialog(parent)
    , _icon(0)
    , _name(0)
    , _version(0)
    , _built(0)
    , _footer(0)
    , _updateButton(0)
    , _copyButton(0)
    , _checker(0)
    , _poll(0)
{
    // No custom frame here: WindowChrome gives every dialog the same caption
    // bar with its buttons, so the window is an ordinary dialog.
    setWindowTitle(aboutText("menu.help.about", "About"));
    setWindowIcon(AppIcons::appIcon());
    setMinimumWidth(420);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(26, 10, 26, 18);
    root->setSpacing(0);

    _icon = new QLabel(this);
    _icon->setAlignment(Qt::AlignHCenter);
    _icon->setPixmap(AppIcons::appIcon().pixmap(96, 96));
    root->addWidget(_icon);
    root->addSpacing(12);

    _name = new QLabel(QString::fromUtf8(UNIQUE_APP_NAME), this);
    QFont nameFont = _name->font();
    nameFont.setPointSize(20);
    nameFont.setBold(true);
    _name->setFont(nameFont);
    _name->setAlignment(Qt::AlignHCenter);
    root->addWidget(_name);
    root->addSpacing(8);

    _version = new QLabel(this);
    _version->setAlignment(Qt::AlignHCenter);
    root->addWidget(_version);
    root->addSpacing(4);

    _built = new QLabel(this);
    _built->setAlignment(Qt::AlignHCenter);
    root->addWidget(_built);
    root->addSpacing(20);

    QHBoxLayout *buttons = new QHBoxLayout;
    buttons->setSpacing(10);
    _updateButton = new QPushButton(this);
    _updateButton->setObjectName(QString::fromUtf8("aboutSecondary"));
    _updateButton->setCursor(Qt::PointingHandCursor);
    connect(_updateButton, SIGNAL(clicked()), this, SLOT(sltCheckUpdates()));
    buttons->addWidget(_updateButton, 1);

    _copyButton = new QPushButton(this);
    _copyButton->setObjectName(QString::fromUtf8("aboutPrimary"));
    _copyButton->setCursor(Qt::PointingHandCursor);
    connect(_copyButton, SIGNAL(clicked()), this, SLOT(sltCopyVersionInfo()));
    buttons->addWidget(_copyButton, 1);
    root->addLayout(buttons);

    root->addSpacing(20);

    _footer = new QLabel(this);
    _footer->setAlignment(Qt::AlignHCenter);
    _footer->setWordWrap(true);
    root->addWidget(_footer);

    _poll = new QTimer(this);
    _poll->setInterval(400);
    connect(_poll, SIGNAL(timeout()), this, SLOT(sltPollUpdates()));
    // A language switch while the window is open rebuilds its texts.
    connect(AppLocale::instance(), SIGNAL(languageChanged(QString)),
            this, SLOT(refreshStrings()));

    refreshStrings();
    applyTheme();
}

//----------------------------------------------

void AboutDialog::applyTheme()
{
    AppSettings *settings = AppSettings::instance();
    const QColor text = settings->textColor();
    const QColor muted = settings->mutedTextColor();
    const QColor panel = settings->panelColor();
    const QColor border = settings->borderColor();
    const QColor accent = settings->accentColor();
    const bool light = settings->isLightTheme();

    const QColor secondaryHover = light ? QColor(panel).darker(105)
                                        : QColor(panel).lighter(118);
    const QColor accentColor = settings->accentColor();
    const QString accentHover = light ? QColor(accentColor).darker(110).name()
                                      : QColor(accentColor).lighter(112).name();
    const QString accentText = accentColor.lightness() >= 128
                                   ? QString::fromUtf8("#101418")
                                   : QString::fromUtf8("#ffffff");

    setStyleSheet(QString::fromUtf8(
        "QPushButton#aboutSecondary { border: 1px solid %1; border-radius: 7px;"
        " background: %2; color: %3; padding: 8px 14px; }"
        "QPushButton#aboutSecondary:hover { background: %4; }"
        "QPushButton#aboutSecondary:disabled { color: %5; }"
        "QPushButton#aboutPrimary { border: 0; border-radius: 7px; background: %6;"
        " color: %7; padding: 9px 16px; font-weight: 600; }"
        "QPushButton#aboutPrimary:hover { background: %8; }")
        .arg(border.name(), panel.name(), text.name(), secondaryHover.name(),
             muted.name(), accent.name(), accentText, accentHover));

    if (_name)
        _name->setStyleSheet(QString::fromUtf8("color: %1;").arg(text.name()));
    if (_version)
        _version->setStyleSheet(QString::fromUtf8("color: %1; font-size: 13px;")
                                    .arg(muted.name()));
    if (_built)
        _built->setStyleSheet(QString::fromUtf8("color: %1; font-size: 12px;")
                                  .arg(muted.name()));
    if (_footer)
        _footer->setStyleSheet(QString::fromUtf8("color: %1; font-size: 11px;")
                                   .arg(muted.name()));
}

//----------------------------------------------

AboutDialog::~AboutDialog()
{
}

//----------------------------------------------

void AboutDialog::showEvent(QShowEvent *event)
{
    QDialog::showEvent(event);
    // WindowChrome reserves the caption band on the first show; size the window
    // to its content afterwards so nothing is clipped and no empty strip stays.
    const int needed = sizeHint().height();
    if (needed > height())
        resize(width(), needed);
}

//----------------------------------------------

QDateTime AboutDialog::buildDateTime()
{
    const QString raw = QString::fromLatin1(__DATE__ " " __TIME__).simplified();
    return QLocale::c().toDateTime(raw, QString::fromUtf8("MMM d yyyy HH:mm"));
}

//----------------------------------------------

QString AboutDialog::buildDateText() const
{
    const QDateTime built = buildDateTime();
    if (!built.isValid())
        return QString::fromLatin1(__DATE__ " " __TIME__);
    return QLocale().toString(built, QLocale::ShortFormat);
}

//----------------------------------------------

QString AboutDialog::versionInfoText() const
{
    return QString::fromUtf8("%1 %2\n%3\nQt %4\n%5")
        .arg(QString::fromUtf8(UNIQUE_APP_NAME),
             QString::fromUtf8(UNIQUE_APP_VERSION),
             aboutText("about.built", "Built: %1").arg(buildDateText()),
             QString::fromLatin1(qVersion()),
             QSysInfo::prettyProductName());
}

//----------------------------------------------

void AboutDialog::refreshStrings()
{
    _version->setText(aboutText("about.version", "Version %1")
                          .arg(QString::fromUtf8(UNIQUE_APP_VERSION)));
    _built->setText(aboutText("about.built", "Built: %1").arg(buildDateText()));
    if (!_poll || !_poll->isActive())
        _updateButton->setText(aboutText("about.update", "Check for updates"));
    _copyButton->setText(aboutText("about.copy", "Copy version info"));

    const QDateTime built = buildDateTime();
    const int year = built.isValid() ? built.date().year() : QDate::currentDate().year();
    _footer->setText(aboutText("about.copyright", "© %1 %2. All rights reserved. · %3")
                         .arg(QString::number(year),
                              QString::fromUtf8(UNIQUE_APP_NAME),
                              QString::fromUtf8("e-face@bk.ru")));
}

//----------------------------------------------

void AboutDialog::sltCopyVersionInfo()
{
    QApplication::clipboard()->setText(versionInfoText());
    _copyButton->setText(aboutText("about.copied", "Copied"));
    QTimer::singleShot(1500, this, SLOT(sltRestoreCopyLabel()));
}

//----------------------------------------------

void AboutDialog::sltRestoreCopyLabel()
{
    _copyButton->setText(aboutText("about.copy", "Copy version info"));
}

//----------------------------------------------

void AboutDialog::sltCheckUpdates()
{
    if (!_checker)
        _checker = new UpdateChecker(this);
    if (_checker->isBusy())
        return;
    _updateButton->setEnabled(false);
    _updateButton->setText(aboutText("about.checking", "Checking for updates…"));
    _checker->check(true);
    _poll->start();
}

//----------------------------------------------

void AboutDialog::sltPollUpdates()
{
    if (_checker && _checker->isBusy())
        return;
    _poll->stop();
    _updateButton->setEnabled(true);
    _updateButton->setText(aboutText("about.update", "Check for updates"));
}
