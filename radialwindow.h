#include "radialCard.h"
#include <QWidget>
#include <config.h>
#include <qwindow.h>
#include <vector>

class radialWindow : public QWidget {
  Q_OBJECT

public:
  explicit radialWindow(QWidget *parent = nullptr);
  virtual ~radialWindow() = default;
  RadialCard *addCard(const QString &label, const QIcon &icon = QIcon());
  void gencards(std::vector<option> options);

protected:
  void resizeEvent(QResizeEvent *event) override;
  void showEvent(QShowEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  void wheelEvent(QWheelEvent *event) override;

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
};
