#ifndef PROJECTCONTEXT_H
#define PROJECTCONTEXT_H

#include "appsettings.h"
//----------------------------------------------
#include <QObject>
#include <QString>

class FileChangeStore;
class KnowledgeStore;
class ProjectWorkspace;
class RequestHistory;

//----------------------------------------------

class ProjectContextNotifier : public QObject
{
    Q_OBJECT
public:
    ProjectContextNotifier();
signals:
    void activeChanged(ProjectContext *context);
};

//----------------------------------------------

class ProjectContext : public QObject
{
    Q_OBJECT
    friend class AppSettings;
public:
    explicit ProjectContext(const QString &root, QObject *parent = 0);
    virtual ~ProjectContext();

    static ProjectContext *active();
    static ProjectContext *instance() { return active(); }
    static void setActive(ProjectContext *context);
    static ProjectContext *open(const QString &root, QObject *parent = 0);
    static void closeActive();
    static ProjectContextNotifier *notifier();
    static QString storeDirFor(const QString &root);

    void activate();
    bool isActive() const;
    bool isOpen() const;

    QString root() const;
    QString projectRoot() const { return _root; }
    QString storeDir() const;
    QString chatsDir() const;
    QString projectIniPath() const;

    ProjectWorkspace *workspace() const;
    KnowledgeStore *knowledgeStore() const;
    FileChangeStore *fileChangeStore() const;
    RequestHistory *requestHistory() const;

    WorkspaceSettings &settings();
    const WorkspaceSettings &settings() const;
    WorkspaceSettings &projectSettings() { return _settings; }
    const WorkspaceSettings &projectSettings() const { return _settings; }

    UsageStats &usageStats() { return _usage; }
    const UsageStats &usageStats() const { return _usage; }
    UsageStats projectUsage() const { return _usage; }

    bool isStateLoaded() const { return _stateLoaded; }
    void setStateLoaded(bool loaded) { _stateLoaded = loaded; }

signals:
    void fileChangesChanged();
    void fileChangeLoadProgress(int current, int total, QString path);
    void knowledgeIndexChanged();
    void activated();

private:
    ProjectContext(const QString &root, QObject *parent, bool attachSettings);

    QString               _root;
    ProjectWorkspace     *_workspace;
    KnowledgeStore       *_knowledge;
    FileChangeStore      *_fileChanges;
    RequestHistory       *_requestHistory;
    WorkspaceSettings     _settings;
    UsageStats            _usage;
    bool                  _stateLoaded;
};

#endif // PROJECTCONTEXT_H
