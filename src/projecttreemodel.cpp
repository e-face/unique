#include "projecttreemodel.h"
//----------------------------------------------
#include <QDir>
#include <QFileInfo>
#include <QFileSystemWatcher>
#include <QMimeData>
#include <QUrl>
//----------------------------------------------

ProjectTreeModel::ProjectTreeModel(QObject *parent)
    : QAbstractItemModel(parent)
    , _root(new Node())
    , _watcher(new QFileSystemWatcher(this))
{
    _root->isDir = true;
    _root->loaded = true;
    connect(_watcher, SIGNAL(directoryChanged(QString)),
            this, SLOT(sltDirectoryChanged(QString)));
}

//----------------------------------------------

ProjectTreeModel::~ProjectTreeModel()
{
    clearNode(_root);
    delete _root;
    _root = 0;
}

//----------------------------------------------

void ProjectTreeModel::clearNode(Node *node)
{
    if (!node)
        return;
    for (int i = 0; i < node->children.size(); ++i)
    {
        clearNode(node->children.at(i));
        delete node->children.at(i);
    }
    node->children.clear();
}

//----------------------------------------------

ProjectTreeModel::Node *ProjectTreeModel::nodeFor(const QModelIndex &index) const
{
    if (!index.isValid())
        return _root;
    return static_cast<Node *>(index.internalPointer());
}

//----------------------------------------------

QModelIndex ProjectTreeModel::setRoot(const QString &rootPath)
{
    beginResetModel();
    _watcher->removePaths(_watcher->directories());
    clearNode(_root);
    _rootPath = QDir::cleanPath(rootPath);
    if (!_rootPath.isEmpty() && QDir(_rootPath).exists())
    {
        Node *rootNode = new Node();
        rootNode->path = _rootPath;
        rootNode->name = QDir(_rootPath).dirName();
        if (rootNode->name.isEmpty())
            rootNode->name = _rootPath;
        rootNode->isDir = true;
        rootNode->loaded = false;
        rootNode->parent = _root;
        _root->children.append(rootNode);
    }
    else
    {
        _rootPath.clear();
    }
    endResetModel();

    if (_root->children.isEmpty())
        return QModelIndex();
    return createIndex(0, 0, _root->children.at(0));
}

//----------------------------------------------

QString ProjectTreeModel::filePath(const QModelIndex &index) const
{
    Node *node = nodeFor(index);
    return node ? node->path : QString();
}

//----------------------------------------------

QModelIndex ProjectTreeModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return QModelIndex();
    Node *parentNode = nodeFor(parent);
    if (!parentNode || row < 0 || row >= parentNode->children.size())
        return QModelIndex();
    return createIndex(row, column, parentNode->children.at(row));
}

//----------------------------------------------

QModelIndex ProjectTreeModel::parent(const QModelIndex &child) const
{
    if (!child.isValid())
        return QModelIndex();
    Node *node = nodeFor(child);
    if (!node || !node->parent || node->parent == _root)
        return QModelIndex();
    Node *parentNode = node->parent;
    Node *grand = parentNode->parent ? parentNode->parent : _root;
    const int row = grand->children.indexOf(parentNode);
    if (row < 0)
        return QModelIndex();
    return createIndex(row, 0, parentNode);
}

//----------------------------------------------

int ProjectTreeModel::rowCount(const QModelIndex &parent) const
{
    if (parent.column() > 0)
        return 0;
    Node *node = nodeFor(parent);
    return node ? node->children.size() : 0;
}

//----------------------------------------------

int ProjectTreeModel::columnCount(const QModelIndex &) const
{
    return 1;
}

//----------------------------------------------

QVariant ProjectTreeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();
    Node *node = nodeFor(index);
    if (!node)
        return QVariant();
    switch (role)
    {
    case Qt::DisplayRole:
    case Qt::EditRole:
        return node->name;
    case Qt::DecorationRole:
        return iconFor(node->path, node->isDir);
    case Qt::ToolTipRole:
        return QDir::toNativeSeparators(node->path);
    default:
        return QVariant();
    }
}

//----------------------------------------------

Qt::ItemFlags ProjectTreeModel::flags(const QModelIndex &index) const
{
    Qt::ItemFlags f = QAbstractItemModel::flags(index);
    if (!index.isValid())
        return f;
    Node *node = nodeFor(index);
    if (!node)
        return f;
    f |= Qt::ItemIsDragEnabled;
    if (node->isDir)
        f |= Qt::ItemIsDropEnabled;
    return f;
}

//----------------------------------------------

bool ProjectTreeModel::hasChildren(const QModelIndex &parent) const
{
    if (!parent.isValid())
        return !_root->children.isEmpty();
    Node *node = nodeFor(parent);
    if (!node || !node->isDir)
        return false;
    if (!node->loaded)
        return true;            // an expander appears before the level is read
    return !node->children.isEmpty();
}

//----------------------------------------------

bool ProjectTreeModel::canFetchMore(const QModelIndex &parent) const
{
    Node *node = nodeFor(parent);
    if (!node || !node->isDir)
        return false;
    return !node->loaded;
}

//----------------------------------------------

void ProjectTreeModel::fetchMore(const QModelIndex &parent)
{
    Node *node = nodeFor(parent);
    if (!node || !node->isDir || node->loaded)
        return;
    node->loaded = true;

    QDir dir(node->path);
    if (!dir.exists())
        return;
    // One level only, and only now: the directory that is actually expanded.
    const QFileInfoList entries = dir.entryInfoList(
        QDir::AllEntries | QDir::NoDotAndDotDot,
        QDir::DirsFirst | QDir::Name | QDir::IgnoreCase);
    if (entries.isEmpty())
        return;

    beginInsertRows(parent, 0, entries.size() - 1);
    node->children.reserve(entries.size());
    for (int i = 0; i < entries.size(); ++i)
    {
        const QFileInfo &info = entries.at(i);
        Node *child = new Node();
        child->path = info.absoluteFilePath();
        child->name = info.fileName();
        child->isDir = info.isDir();
        child->parent = node;
        node->children.append(child);
    }
    endInsertRows();
    if (!_watcher->directories().contains(node->path))
        _watcher->addPath(node->path);
}

//----------------------------------------------

QIcon ProjectTreeModel::iconFor(const QString &path, bool isDir) const
{
    if (isDir)
    {
        if (_folderIcon.isNull())
            _folderIcon = _iconProvider.icon(QFileIconProvider::Folder);
        return _folderIcon;
    }
    QString suffix = QFileInfo(path).suffix().toLower();
    if (suffix.isEmpty())
        suffix = QFileInfo(path).fileName().startsWith(QChar('.'))
                 ? QFileInfo(path).fileName().toLower()
                 : QString::fromUtf8("(noext)");
    if (_suffixIcons.contains(suffix))
        return _suffixIcons.value(suffix);
    const QIcon icon = _iconProvider.icon(QFileInfo(path));
    _suffixIcons.insert(suffix, icon);
    return icon;
}

//----------------------------------------------

QStringList ProjectTreeModel::mimeTypes() const
{
    return QStringList() << QString::fromUtf8("text/uri-list");
}

//----------------------------------------------

QMimeData *ProjectTreeModel::mimeData(const QModelIndexList &indexes) const
{
    QList<QUrl> urls;
    for (int i = 0; i < indexes.size(); ++i)
    {
        if (indexes.at(i).column() != 0)
            continue;
        const QString path = filePath(indexes.at(i));
        if (!path.isEmpty())
            urls.append(QUrl::fromLocalFile(path));
    }
    if (urls.isEmpty())
        return 0;
    QMimeData *data = new QMimeData();
    data->setUrls(urls);
    return data;
}

//----------------------------------------------

ProjectTreeModel::Node *ProjectTreeModel::findNode(const QString &cleanPath) const
{
    if (cleanPath.isEmpty())
        return 0;
    return findNodeIn(_root, cleanPath);
}

//----------------------------------------------

ProjectTreeModel::Node *ProjectTreeModel::findNodeIn(Node *node,
                                                     const QString &cleanPath) const
{
    if (!node)
        return 0;
    for (int i = 0; i < node->children.size(); ++i)
    {
        Node *child = node->children.at(i);
        if (child->path == cleanPath)
            return child;
        if (child->isDir && child->loaded)
        {
            Node *found = findNodeIn(child, cleanPath);
            if (found)
                return found;
        }
    }
    return 0;
}

//----------------------------------------------

QModelIndex ProjectTreeModel::indexForNode(Node *node) const
{
    if (!node || node == _root)
        return QModelIndex();
    Node *parentNode = node->parent ? node->parent : _root;
    const int row = parentNode->children.indexOf(node);
    if (row < 0)
        return QModelIndex();
    return createIndex(row, 0, node);
}

//----------------------------------------------

void ProjectTreeModel::sltDirectoryChanged(const QString &path)
{
    Node *node = findNode(QDir::cleanPath(path));
    if (!node || !node->isDir)
        return;
    const QModelIndex parentIndex = indexForNode(node);
    if (!node->children.isEmpty())
    {
        beginRemoveRows(parentIndex, 0, node->children.size() - 1);
        for (int i = 0; i < node->children.size(); ++i)
        {
            clearNode(node->children.at(i));
            delete node->children.at(i);
        }
        node->children.clear();
        endRemoveRows();
    }
    node->loaded = false;
    fetchMore(parentIndex);
}
