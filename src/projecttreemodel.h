#ifndef PROJECTTREEMODEL_H
#define PROJECTTREEMODEL_H

//----------------------------------------------
#include <QAbstractItemModel>
#include <QFileIconProvider>
#include <QHash>
#include <QIcon>
#include <QString>
#include <QStringList>
#include <QVector>

class QFileSystemWatcher;
class QThreadPool;

//----------------------------------------------

/**
 * @brief Lazy tree of the project directory.
 *
 * Only the level that is on screen is read: a directory is listed when the
 * view asks for its children (expand), never the whole project at once.
 * The listing runs on a worker thread: setRoot and fetchMore return at once,
 * and the rows are inserted in the UI thread when the worker delivers them.
 * This replaces QFileSystemModel, whose directory listing is delivered to the
 * UI thread as one blocking meta-call (measured at 5.6 s on this project).
 */
class ProjectTreeModel : public QAbstractItemModel
{
    Q_OBJECT
public:
    explicit ProjectTreeModel(QObject *parent = 0);
    ~ProjectTreeModel();

    /** Bind the model to a new project root; returns the root node index. */
    QModelIndex setRoot(const QString &rootPath);
    QString     rootPath() const { return _rootPath; }
    QString     filePath(const QModelIndex &index) const;

    virtual QModelIndex index(int row, int column,
                              const QModelIndex &parent = QModelIndex()) const;
    virtual QModelIndex parent(const QModelIndex &child) const;
    virtual int         rowCount(const QModelIndex &parent = QModelIndex()) const;
    virtual int         columnCount(const QModelIndex &parent = QModelIndex()) const;
    virtual QVariant    data(const QModelIndex &index, int role) const;
    virtual Qt::ItemFlags flags(const QModelIndex &index) const;
    virtual bool        hasChildren(const QModelIndex &parent = QModelIndex()) const;
    virtual bool        canFetchMore(const QModelIndex &parent) const;
    virtual void        fetchMore(const QModelIndex &parent);

    virtual QStringList mimeTypes() const;
    virtual QMimeData  *mimeData(const QModelIndexList &indexes) const;

public slots:
    void sltDirectoryChanged(const QString &path);

private slots:
    void sltDirectoryListed(qulonglong generation, qulonglong requestId,
                            const QString &path, int dirCount,
                            const QStringList &paths, bool exists);

private:
    struct Node
    {
        QString         path;
        QString         name;
        bool            isDir;
        bool            loaded;
        bool            loading;
        qulonglong      requestId;
        Node           *parent;
        QVector<Node *> children;
        Node() : isDir(false), loaded(false), loading(false), requestId(0), parent(0) {}
    };

    Node  *nodeFor(const QModelIndex &index) const;
    void   clearNode(Node *node);
    void   startDirectoryFetch(Node *node);
    QIcon  iconFor(const QString &path, bool isDir) const;
    Node  *findNode(const QString &cleanPath) const;
    Node  *findNodeIn(Node *node, const QString &cleanPath) const;
    QModelIndex indexForNode(Node *node) const;

    Node               *_root;          // invisible root
    QString             _rootPath;
    QFileSystemWatcher *_watcher;
    QThreadPool        *_pool;
    qulonglong          _generation;
    qulonglong          _nextRequestId;
    mutable QFileIconProvider       _iconProvider;
    mutable QIcon                   _folderIcon;
    mutable QHash<QString, QIcon>   _suffixIcons;
};

#endif // PROJECTTREEMODEL_H
