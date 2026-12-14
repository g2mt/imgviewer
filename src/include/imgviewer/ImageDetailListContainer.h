#pragma once
#include <QWidget>

class Filter;
class ImageDetailList;
class QLineEdit;
class QMenu;

class ImageDetailListContainer : public QWidget {
public:
  ImageDetailListContainer(Filter *filter, QWidget *parent = nullptr);

  ImageDetailList *imageList() const { return m_imageList; }

private:
  void setupSortMenu(Filter *filter);

  ImageDetailList *m_imageList;
  QLineEdit *m_filterInput;
  QMenu *m_sortMenu = nullptr;
};
