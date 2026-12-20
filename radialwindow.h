#include "radialCard.h"
#include <QWidget>
#include <config.h>
#include <qevent.h>
#include <qwindow.h>
#include <stack>
#include <vector>

class radialWindow : public QWidget {
  Q_OBJECT

public:
  explicit radialWindow(QWidget *parent = nullptr);
  virtual ~radialWindow() = default;
  RadialCard *addCard(const QString &label, const QIcon &icon = QIcon());
  void gencards(std::vector<option> options);
  void clearCards();
  void back();

protected:
  void resizeEvent(QResizeEvent *event) override;
  void showEvent(QShowEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;
  void hideEvent(QHideEvent *event) override;

private:
  void initWaylandLayerShell();
  QPoint get_cpos();
  QPoint pos;
  void updateCardPositions();
  QList<RadialCard *> m_cards;
  int m_menuRadius = 75 / 2; // Distance from cursor center to card center
  int m_wind = 150;
  int m_maxcards = 6;
  int m_currentPage = 0;
  int m_scrollAccumulator = 0;
  int m_scrollThreshold = 240;
  std::vector<option> new_dat;
  std::stack<std::vector<option>> old_dat;
};
