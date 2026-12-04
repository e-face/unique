#ifndef VCSREPO_H
#define VCSREPO_H

//----------------------------------------------
#include <QByteArray>
#include <QString>
#include <QStringList>

class QWidget;

//----------------------------------------------

/**
 * @brief Git repository in a project directory.
 * A repository is recognized only when that directory itself contains .git.
 */
class VcsRepo
{
public:
    static bool isRepository(const QString &root);
    static QString currentBranch(const QString &root);
    static QString gitProgram();

    static bool run(QWidget *parent, const QString &root, const QStringList &args,
                    const QByteArray &input, QString *text, bool *canceled);

    static QStringList localBranches(QWidget *parent, const QString &root,
                                     QString *text, bool *canceled);

private:
    static qint64 branchListSignature(const QString &root);
    static QString     s_branchRoot;
    static QStringList s_branchList;
    static QString     s_branchText;
    static qint64      s_branchSignature;
};

#endif // VCSREPO_H
