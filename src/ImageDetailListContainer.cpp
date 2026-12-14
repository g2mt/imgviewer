#include <imgviewer/Filter.h>
#include <imgviewer/ImageDetailList.h>
#include <imgviewer/ImageDetailListContainer.h>

#include <QActionGroup>
#include <QHBoxLayout>
#include <QIcon>
#include <QLineEdit>
#include <QMenu>
#include <QToolButton>
#include <QVBoxLayout>

ImageDetailListContainer::ImageDetailListContainer(Filter *filter,
                                                   QWidget *parent)
    : QWidget(parent) {
  QVBoxLayout *layout = new QVBoxLayout(this);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(0);

  m_imageList = new ImageDetailList(filter);
  layout->addWidget(m_imageList, 1);

  m_sortMenu = new QMenu("Sort", this);
  setupSortMenu(filter);

  QHBoxLayout *searchLayout = new QHBoxLayout();
  searchLayout->setContentsMargins(0, 0, 0, 0);
  m_filterInput = new QLineEdit();
  m_filterInput->setPlaceholderText("Search images...");
  m_filterInput->addAction(QIcon::fromTheme("edit-find"),
                           QLineEdit::LeadingPosition);
  m_filterInput->setClearButtonEnabled(true);
  searchLayout->addWidget(m_filterInput, 1);

  QToolButton *sortButton = new QToolButton();
  sortButton->setIcon(QIcon::fromTheme("view-sort-ascending"));
  sortButton->setPopupMode(QToolButton::InstantPopup);
  sortButton->setMenu(m_sortMenu);
  sortButton->setToolTip("Sort images");
  sortButton->setAccessibleName("Sort images");
  searchLayout->addWidget(sortButton);
  layout->addLayout(searchLayout);

  connect(m_filterInput, &QLineEdit::textChanged, filter,
          &Filter::setSearch);
}

void ImageDetailListContainer::setupSortMenu(Filter *filter) {
  QActionGroup *sortGroup = new QActionGroup(this);
  sortGroup->setExclusive(true);

  auto makeSortAction = [&](const QString &text, SortBy sortBy,
                            bool checked = false) {
    QAction *action = m_sortMenu->addAction(text);
    action->setCheckable(true);
    action->setChecked(checked);
    action->setData(static_cast<int>(sortBy));
    sortGroup->addAction(action);
    return action;
  };
  makeSortAction("Name", SortBy::Name, true);
  makeSortAction("Date Created", SortBy::DateCreated);
  makeSortAction("Date Modified", SortBy::DateModified);

  m_sortMenu->addSeparator();
  QAction *descAction = m_sortMenu->addAction("Descending");
  descAction->setCheckable(true);
  QAction *natAction = m_sortMenu->addAction("Natural Sort");
  natAction->setCheckable(true);

  auto applySort = [filter, descAction, natAction]() {
    filter->setDescending(descAction->isChecked());
    filter->setNaturalSort(natAction->isChecked());
  };
  connect(sortGroup, &QActionGroup::triggered, this,
          [filter, applySort](QAction *action) {
            filter->setSortBy(static_cast<SortBy>(action->data().toInt()));
            applySort();
          });
  connect(descAction, &QAction::toggled, this,
          [applySort](bool) { applySort(); });
  connect(natAction, &QAction::toggled, this,
          [applySort](bool) { applySort(); });
}
