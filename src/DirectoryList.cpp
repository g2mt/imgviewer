#include "imgviewer/DirectoryEntry.h"
#include <imgviewer/DirectoryList.h>
#include <imgviewer/Filter.h>

#include <QDir>
#include <QFileInfo>
#include <functional>
#include <QHeaderView>
#include <QIcon>
#include <qassert.h>
#include <qsharedpointer.h>

namespace {

enum { TypeRole = Qt::UserRole, DateRole = Qt::UserRole + 1,
       RecursiveRole = Qt::UserRole + 2 };

class DirTreeItem : public QTreeWidgetItem {
public:
  using QTreeWidgetItem::QTreeWidgetItem;

private:
  bool operator<(const QTreeWidgetItem &other) const override {
    int col = treeWidget() ? treeWidget()->sortColumn() : 0;
    if (col == 0) {
      int a = data(0, TypeRole).toInt();
      int b = other.data(0, TypeRole).toInt();
      if (a != b)
        return a < b;
      return text(1).compare(other.text(1), Qt::CaseInsensitive) < 0;
    }
    if (col == 2 || col == 3)
      return data(col, DateRole).toDateTime() <
             other.data(col, DateRole).toDateTime();
    return QTreeWidgetItem::operator<(other);
  }
};

} // namespace

DirectoryList::DirectoryList(Filter *filter, QWidget *parent)
    : QTreeWidget(parent), m_filter(filter) {
  setHeaderLabels({"", "Name", "Created", "Modified"});
  header()->setStretchLastSection(true);
  header()->setSectionResizeMode(0, QHeaderView::ResizeToContents);
  setRootIsDecorated(false);
  setSelectionMode(QAbstractItemView::SingleSelection);
  setSortingEnabled(true);
  sortByColumn(1, Qt::AscendingOrder);

  populate();
  connect(m_filter, &Filter::dirEntriesLoaded, this, &DirectoryList::populate);
  connect(this, &QTreeWidget::itemActivated, this,
          &DirectoryList::onItemActivated);
}

void DirectoryList::populate() {
  clear();

  auto upEntry = QSharedPointer<DirectoryEntry>(UpDirectoryEntry::create());
  QTreeWidgetItem *upItem = new DirTreeItem(this);
  upItem->setIcon(0, QIcon::fromTheme("go-up"));
  upItem->setText(1, "..");
  upItem->setData(0, TypeRole, static_cast<int>(BaseDirectoryEntry::EntryType::Up));
  upItem->setData(1, Qt::UserRole, QVariant::fromValue(upEntry));

  auto appendEntry = [this](const QSharedPointer<BaseDirectoryEntry> &baseEntry,
                            bool recursive) {
    if (baseEntry->entryType() != BaseDirectoryEntry::EntryType::Dir &&
        baseEntry->entryType() != DirectoryEntry::EntryType::Archive &&
        baseEntry->entryType() != DirectoryEntry::EntryType::Pdf)
      return;

    QSharedPointer<DirectoryEntry> entry =
        qSharedPointerCast<DirectoryEntry>(baseEntry);
    QTreeWidgetItem *item = new DirTreeItem(this);
    item->setData(0, TypeRole, static_cast<int>(baseEntry->entryType()));
    item->setData(0, RecursiveRole, recursive);
    QIcon icon;
    if (baseEntry->entryType() == BaseDirectoryEntry::EntryType::Dir)
      icon = QIcon::fromTheme("folder");
    else if (baseEntry->entryType() == BaseDirectoryEntry::EntryType::Pdf)
      icon = QIcon::fromTheme("application-pdf");
    else
      icon = QIcon::fromTheme("application-x-archive",
                              QIcon::fromTheme("package-x-generic"));
    item->setIcon(0, icon);
    item->setText(1, baseEntry->name());
    item->setText(2, entry->birthTime().toString(Qt::ISODate));
    item->setText(3, entry->lastModified().toString(Qt::ISODate));
    item->setData(2, DateRole, entry->birthTime());
    item->setData(3, DateRole, entry->lastModified());
    item->setData(1, Qt::UserRole, QVariant::fromValue(entry));
  };

  const auto &entries = m_filter->dirEntries();
  for (const auto &entry : entries)
    appendEntry(entry, false);

  if (m_recursiveSearch) {
    // Walk the whole subtree so the search can find entries at any depth.
    std::function<void(const QString &)> collect =
        [&](const QString &dirPath) {
          const QFileInfoList infos = QDir(dirPath).entryInfoList(
              QDir::Dirs | QDir::Files | QDir::NoDotAndDotDot, QDir::Name);
          for (const QFileInfo &info : infos) {
            auto childEntry = DirectoryEntry::fromFileInfo(info);
            if (!childEntry)
              continue;
            if (childEntry->entryType() ==
                BaseDirectoryEntry::EntryType::Dir)
              collect(info.absoluteFilePath());
            appendEntry(childEntry, true);
          }
        };

    for (const auto &baseEntry : entries) {
      if (baseEntry->entryType() != BaseDirectoryEntry::EntryType::Dir)
        continue;

      QSharedPointer<DirectoryEntry> entry =
          qSharedPointerCast<DirectoryEntry>(baseEntry);
      if (!entry->url().isLocalFile())
        continue;

      collect(entry->url().toLocalFile());
    }
  }

  setSearch(m_search);
}

void DirectoryList::setRecursiveSearch(bool enabled) {
  if (m_recursiveSearch == enabled)
    return;
  m_recursiveSearch = enabled;
  populate();
}

void DirectoryList::setSearch(const QString &search) {
  m_search = search;
  for (int i = 0; i < topLevelItemCount(); ++i) {
    QTreeWidgetItem *item = topLevelItem(i);
    bool visible =
        (!item->data(0, RecursiveRole).toBool() || !search.isEmpty()) &&
        (search.isEmpty() || item->text(1).contains(search, Qt::CaseInsensitive));
    item->setHidden(!visible);
  }
}

void DirectoryList::onItemActivated(QTreeWidgetItem *item, int column) {
  Q_UNUSED(column);
  QVariant data = item->data(1, Qt::UserRole);
  QSharedPointer<DirectoryEntry> entry =
      data.value<QSharedPointer<DirectoryEntry>>();
  Q_ASSERT(entry);
  m_filter->navigateDirectory(entry);
}
