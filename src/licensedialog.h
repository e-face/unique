#ifndef LICENSEDIALOG_H
#define LICENSEDIALOG_H

#include <QDialog>

class QPlainTextEdit;

class LicenseDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LicenseDialog(QWidget *parent = 0);

private slots:
    void sltCopy();

private:
    QPlainTextEdit *_text;
};

#endif // LICENSEDIALOG_H
