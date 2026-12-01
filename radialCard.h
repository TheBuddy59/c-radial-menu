#pragma once

#include <QIcon>
#include <QString>
#include <QWidget>
#include <qpainterpath.h>
#include <qtmetamacros.h>
#include <qtransform.h>
#include <qwidget.h>

class RadialCard : public QWidget {
  Q_OBJECT
public:
  explicit RadialCard(const QString &label, const QIcon &icon = QIcon(),
                      QWidget *parent = nullptr);
  QPainterPath createShapePath(QPointF center, double anglestep, int num,
                               double start = 0);
  void setSelected(bool selected);
  void trigger();
signals:
  void hovered(RadialCard *card);
  void clicked();

protected:
  void paintEvent(QPaintEvent *event) override;
  void enterEvent(QEnterEvent *event) override;
  void leaveEvent(QEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;

private:
  QString m_label;
  QIcon m_icon;
  int numcards;
  int cardnum;
  int m_cardsize = 75;
  bool m_hovered = false;
  QPainterPath m_path;
  bool m_selected = false;
};
