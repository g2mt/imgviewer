#include <imgviewer/DirectoryList.h>
#include <imgviewer/DirectoryListContainer.h>

#include <QHBoxLayout>
#include <QIcon>
#include <QLineEdit>
#include <QToolButton>
#include <QVBoxLayout>

DirectoryListContainer::DirectoryListContainer(Filter *filter, QWidget *parent)
    : QWidget(parent) {
  QVBoxLayout *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);

  m_dirList = new DirectoryList(filter);
  layout->addWidget(m_dirList, 1);

  QHBoxLayout *searchLayout = new QHBoxLayout();
  searchLayout->setContentsMargins(0, 0, 0, 0);
  m_filterInput = new QLineEdit();
  m_filterInput->setPlaceholderText("Search directory...");
  m_filterInput->setClearButtonEnabled(true);
  searchLayout->addWidget(m_filterInput, 1);

  m_recursiveSearchButton = new QToolButton();
  m_recursiveSearchButton->setIcon(QIcon::fromTheme("folder-open"));
  m_recursiveSearchButton->setToolButtonStyle(Qt::ToolButtonIconOnly);
  m_recursiveSearchButton->setCheckable(true);
  m_recursiveSearchButton->setAccessibleName("Recursive search");
  m_recursiveSearchButton->setToolTip("Search subdirectories recursively");
  searchLayout->addWidget(m_recursiveSearchButton);
  layout->addLayout(searchLayout);

  connect(m_filterInput, &QLineEdit::textChanged, this,
          &DirectoryListContainer::filterDirectory);
  connect(m_recursiveSearchButton, &QToolButton::toggled, m_dirList,
          &DirectoryList::setRecursiveSearch);
}

void DirectoryListContainer::filterDirectory(const QString &text) {
  m_dirList->setSearch(text);
}
