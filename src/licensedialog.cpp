#include "licensedialog.h"
//----------------------------------------------
#include <QApplication>
#include <QClipboard>
#include <QDialogButtonBox>
#include <QFile>
#include <QFontDatabase>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QVBoxLayout>

//----------------------------------------------

LicenseDialog::LicenseDialog(QWidget *parent)
    : QDialog(parent)
    , _text(0)
{
    setWindowTitle(tr("License"));
    resize(700, 520);

    QVBoxLayout *root = new QVBoxLayout(this);
    root->setContentsMargins(12, 12, 12, 12);
    root->setSpacing(8);

    _text = new QPlainTextEdit(this);
    _text->setReadOnly(true);
    _text->setLineWrapMode(QPlainTextEdit::NoWrap);
    _text->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));

    QFile file(QString::fromLatin1(":/LICENSE"));
    if (file.open(QIODevice::ReadOnly | QIODevice::Text))
        _text->setPlainText(QString::fromUtf8(file.readAll()));
    else
        _text->setPlainText(tr("The license text could not be loaded."));
    root->addWidget(_text, 1);

    QDialogButtonBox *buttons = new QDialogButtonBox(this);
    QPushButton *copyButton = buttons->addButton(tr("Copy"), QDialogButtonBox::ActionRole);
    QPushButton *closeButton = buttons->addButton(tr("Close"), QDialogButtonBox::AcceptRole);
    connect(copyButton, SIGNAL(clicked()), this, SLOT(sltCopy()));
    connect(closeButton, SIGNAL(clicked()), this, SLOT(accept()));
    root->addWidget(buttons);
}

//----------------------------------------------

void LicenseDialog::sltCopy()
{
    if (!_text)
        return;
    QApplication::clipboard()->setText(_text->toPlainText());
}
