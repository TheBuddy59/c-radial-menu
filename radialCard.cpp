#include "radialCard.h"
#include <QMouseEvent>
#include <QPainter>
#include <QPainterPath>
#include <cmath>
#include <qapplication.h>
#include <qnamespace.h>
#include <qpainter.h>
#include <qpainterpath.h>

RadialCard::RadialCard(const QString &label, const QIcon &icon, QWidget *parent)
    : QWidget(parent), m_label(label), m_icon(icon) {}
QPainterPath RadialCard::createShapePath(QPointF center, double anglestep,
                                         int num, double start) {
  QPainterPath path;

  double startdeg = -qRadiansToDegrees(start);
  double angle = -qRadiansToDegrees(anglestep);
  QRectF boundingRect(center.x() - 75, center.y() - 75, m_cardsize * 2,
                      m_cardsize * 2);
  path.moveTo(center);
  path.arcTo(boundingRect, startdeg, angle);
  path.closeSubpath();
  update();
  m_path = path;
  setMask(QRegion(m_path.toFillPolygon().toPolygon()));
  return path;
}
void RadialCard::setSelected(bool selected) {
  if (m_selected != selected) {
    m_selected = selected;
    update();
  }
}

void RadialCard::trigger() { emit clicked(); }
void RadialCard::enterEvent(QEnterEvent *) {
  m_hovered = true;
  emit hovered(this); // <-- Notify radialWindow which card is under the mouse
  update();
}

void RadialCard::paintEvent(QPaintEvent *event) {
  if (m_path.isEmpty())
    return;

  QPainter p(this);
  p.setRenderHint(QPainter::Antialiasing);

  // 1. Draw the wedge slice
  p.setBrush(m_hovered ? QColor(70, 130, 230, 230) : QColor(40, 44, 52, 220));
  p.setPen(Qt::NoPen);
  p.drawPath(m_path);

  // 2. Find the visual center of this wedge
  QPointF center = m_path.boundingRect().center();

  // 3. Draw Icon (if provided) and Label centered on that point
  if (!m_icon.isNull()) {
    m_icon.paint(&p, QRect(center.x() - 12, center.y() - 20, 24, 24));
    p.setPen(Qt::white);
    p.drawText(QRectF(center.x() - 40, center.y() + 6, 80, 20), Qt::AlignCenter,
               m_label);
  } else {
    p.setPen(Qt::white);
    p.drawText(QRectF(center.x() - 40, center.y() - 12, 80, 24),
               Qt::AlignCenter, m_label);
  }
  bool isActive = m_hovered || m_selected;
  p.setBrush(isActive ? QColor(70, 130, 230, 230) : QColor(40, 44, 52, 220));
}

void RadialCard::leaveEvent(QEvent *) {
  m_hovered = false;
  update();
}

void RadialCard::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton && rect().contains(event->pos())) {
    emit clicked();
  } else if (event->button() == Qt::RightButton) {
    QApplication::exit(0);
  }
}