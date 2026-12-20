#include "radialwindow.h"
#include "config.h"
#include <LayerShellQt/window.h>
#include <QByteArray>
#include <QDebug>
#include <QGuiApplication>
#include <QList>
#include <QLocalSocket>
#include <QPainterPath>
#include <QVBoxLayout>
#include <QWheelEvent>
#include <cmath>
#include <iostream>
#include <qcontainerfwd.h>
#include <qdebug.h>
#include <qguiapplication.h>
#include <qlocalsocket.h>
#include <qlogging.h>
#include <qmargins.h>
#include <qnamespace.h>
#include <qobject.h>
#include <qpa/qplatformnativeinterface.h>
#include <qpainterpath.h>
#include <qpoint.h>
#include <qprocess.h>
#include <sys/socket.h>
#include <vector>

radialWindow::radialWindow(QWidget *parent) : QWidget(parent) {
  this->setAttribute(Qt::WA_TranslucentBackground);
  this->setWindowFlags(Qt::FramelessWindowHint);
  this->setFixedSize(150, 150);
  this->createWinId();
  this->setWindowFlag(Qt::Popup);
  QPoint position = this->get_cpos();
  pos = position;
  QScreen *actscreen = QGuiApplication::screenAt(pos);
  QWindow *winHandle = this->windowHandle();

  if (winHandle) {
    winHandle->setScreen(actscreen);
    LayerShellQt::Window *layerWindow = LayerShellQt::Window::get(winHandle);
    if (layerWindow) {
      layerWindow->setLayer(LayerShellQt::Window::LayerTop);
      layerWindow->setKeyboardInteractivity(
          LayerShellQt::Window::KeyboardInteractivityOnDemand);
      layerWindow->setAnchors(LayerShellQt::Window::Anchors(
          LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorLeft));
      layerWindow->setDesiredSize(QSize(150, 150));
      layerWindow->setWantsToBeOnActiveScreen(true);
      layerWindow->setMargins(QMargins(
          position.x() - (layerWindow->desiredSize().width() / 2),
          position.y() - (layerWindow->desiredSize().height() / 2), 0, 0));
    }
  }
  QVBoxLayout *mainLayout = new QVBoxLayout(this);
  mainLayout->setContentsMargins(0, 0, 0, 0);
  QWidget *container = new QWidget(this);
  container->setObjectName("MainContainer");
  container->setStyleSheet("QWidget#MainContainer {"
                           "  background-color: rgba(0,0,0,128);"
                           "  border-radius: 75px;"
                           "  opacity: .5;"
                           "}");
  mainLayout->addWidget(container);
}
void radialWindow::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);
  updateCardPositions();
}

RadialCard *radialWindow::addCard(const QString &label, const QIcon &icon) {
  auto *card = new RadialCard(label, icon, this);
  m_cards.append(card);
  card->show();
  card->raise(); // Ensures card is always above background widgets
  updateCardPositions();
  return card;
}
void radialWindow::showEvent(QShowEvent *event) {
  QWidget::showEvent(event);

  QWindow *winHandle = this->windowHandle();
  if (!winHandle)
    return;

  LayerShellQt::Window *layerWindow = LayerShellQt::Window::get(winHandle);
  if (!layerWindow)
    return;

  QPoint pos = this->get_cpos();
  int w = this->width();
  int h = this->height();

  layerWindow->setLayer(LayerShellQt::Window::LayerOverlay);
  layerWindow->setExclusiveZone(-1);
  layerWindow->setAnchors(LayerShellQt::Window::Anchors(
      LayerShellQt::Window::AnchorTop | LayerShellQt::Window::AnchorLeft));
  layerWindow->setDesiredSize(QSize(w, h));
  layerWindow->setMargins(QMargins(pos.x() - (w / 2), pos.y() - (h / 2), 0, 0));

  // Force the Wayland surface to commit the updated margins immediately
  winHandle->requestUpdate();
}

void radialWindow::wheelEvent(QWheelEvent *event) {
  if (m_cards.size() <= m_maxcards) {
    QWidget::wheelEvent(event);
    return;
  }

  int delta = event->angleDelta().y();
  if (delta == 0) {
    return;
  }

  // Reset accumulator immediately if the user changes scroll direction
  if ((delta > 0 && m_scrollAccumulator < 0) ||
      (delta < 0 && m_scrollAccumulator > 0)) {
    m_scrollAccumulator = 0;
  }

  m_scrollAccumulator += delta;

  // Wait until accumulated scroll reaches the threshold
  if (std::abs(m_scrollAccumulator) < m_scrollThreshold) {
    event->accept();
    return;
  }

  int totalPages = (m_cards.size() + m_maxcards - 1) / m_maxcards;

  if (m_scrollAccumulator < 0) {
    m_currentPage = (m_currentPage + 1) % totalPages;
  } else {
    m_currentPage = (m_currentPage - 1 + totalPages) % totalPages;
  }

  // Reset accumulator after changing page
  m_scrollAccumulator = 0;

  updateCardPositions();
  event->accept();
}

void radialWindow::updateCardPositions() {
  if (m_cards.isEmpty())
    return;
  int totalCards = m_cards.size();
  int startIdx = m_currentPage * m_maxcards;
  int endIdx = std::min(startIdx + m_maxcards, totalCards);
  int visibleCount = endIdx - startIdx;
  if (int visibleCount = endIdx - startIdx <= 0) {
    return;
  }

  QPoint center = rect().center();
  double angleStep = (2.0 * M_PI) / visibleCount;
  double startAngle = -M_PI / 2.0; // Start at 12 o'clock (top)

  for (int i = 0; i < totalCards; ++i) {
    // Offset by half the card's size so the card is centered on the point
    RadialCard *card = m_cards[i];
    if (i < startIdx || i >= endIdx) {
      card->hide();
      continue;
    }
    int pageIndex = i - startIdx;
    double angle = startAngle + (pageIndex * angleStep);
    QPainterPath path = card->createShapePath(center, angleStep, i, angle);
    double midAngle = angle + (angleStep / 2.0);
    double labelRadius = m_menuRadius * 0.65; // 65% out from center
    QPointF labelPos(center.x() + labelRadius * qCos(midAngle),
                     center.y() + labelRadius * qSin(midAngle));

    // 3. Pass the path and label position to your card
    card->setGeometry(rect()); // Card covers the circle area
    card->show();
    card->raise();
  }
}
void radialWindow::initWaylandLayerShell() {
  this->show();

  QWindow *window = this->windowHandle();
  if (window) {
    QPlatformNativeInterface *native = qApp->platformNativeInterface();

    void *surface = native->nativeResourceForWindow("surface", window);
    if (surface) {
    }
  }
}
#include <QApplication>
#include <QKeyEvent>

void radialWindow::keyPressEvent(QKeyEvent *event) {
  if (event->key() == Qt::Key_Escape) {
    this->close();
  }
  QWidget::keyPressEvent(event);
}

QPoint radialWindow::get_cpos() {
  const std::string sockpath =
      std::string(std::getenv("XDG_RUNTIME_DIR")) + "/hypr/" +
      std::getenv("HYPRLAND_INSTANCE_SIGNATURE") + "/.socket.sock";
  QLocalSocket socket;
  socket.connectToServer(QString().fromStdString(sockpath));

  if (!socket.waitForConnected(100)) {
    qWarning() << "IPC Connect Failed, defaulting to 0,0: "
               << socket.errorString();
    return QPoint(0, 0);
  }
  socket.write("monitors");
  socket.flush();
  QByteArray response;
  while (socket.state() == QLocalSocket::ConnectedState ||
         socket.bytesAvailable() > 0) {
    if (socket.waitForReadyRead(100)) {
      response.append(socket.readAll());
    } else {
      break; // Hyprland closed the connection after sending the full reply
    }
  }
  QList<QStringList> Monitor;
  QList<QString> temp;
  for (auto a : QString(response).split("\n")) {
    if (a.isEmpty()) {
      Monitor.append(temp);
      temp.clear();
    }
    temp.append(a);
  }
  temp.clear();
  Monitor += temp;
  for (int x = 0; x < Monitor.size(); x++) {
    if (Monitor[x].size() < 4 || Monitor[x].isEmpty()) {
      Monitor.removeAt(x);
    } else if (Monitor[x][0] == "") {
      Monitor[x].pop_front();
    }
  }
  response.clear();
  socket.connectToServer(QString().fromStdString(sockpath));
  socket.write("cursorpos");
  socket.flush();
  while (socket.state() == QLocalSocket::ConnectedState ||
         socket.bytesAvailable() > 0) {
    if (socket.waitForReadyRead(100)) {
      response.append(socket.readAll());
    } else {
      break; // Hyprland closed the connection after sending the full reply
    }
  }
  QString pos = response;
  for (auto a : Monitor) {
    if (a.contains("\tfocused: yes")) {
      auto value = a[1].split("at ")[1].split("x");
      qDebug() << value;
      auto cursor = pos.split(", ");
      return QPoint(cursor[0].toInt() - value[0].toInt(),
                    cursor[1].toInt() - value[1].toInt());
    }
  }
  return QPoint(0, 0);
}

void radialWindow::clearCards() {
  this->m_cards.clear();
  auto children = this->children();
  for (int x = 0; x < children.size(); x++) {
    children[x]->deleteLater();
  }
}

void radialWindow::back() {
  if (!this->old_dat.empty()) {
    this->clearCards();
    this->new_dat = this->old_dat.top();
    this->old_dat.pop();
    this->gencards(new_dat);
  } else {
    qDebug() << "already at top page\n";
  }
}

void radialWindow::gencards(std::vector<option> options) {
  if (!this->new_dat.empty()) {
    this->old_dat.push(this->new_dat);
  }
  this->new_dat = options;
  for (uint x = 0; x < options.size(); x++) {
    radialWindow::connect(
        this->addCard(QString().fromStdString(options[x].name)),
        &RadialCard::clicked,
        [opt = options[x], window = this, &config = Config::getInstance()]() {
          if (opt.command.compare("EXIT") == 0) {
            QCoreApplication::quit();
            exit(0);
          } else if (opt.command == "SUBMENU") {
            window->clearCards();
            window->gencards(config.subMenus[opt.name].menu);
          } else if (opt.command == "BACK") {
            window->back();
          } else {
            QString cmd = QString::fromStdString(opt.command);
            QStringList args =
                QProcess::splitCommand(QString::fromStdString(opt.args));

            if (!QProcess::startDetached(cmd, args)) {
              qDebug() << "Failed to launch:" << cmd;
              exit(1);
            }
            QCoreApplication::quit();
            exit(0);
          }
        });
  }
}
void radialWindow::hideEvent(QHideEvent *event) {
  QApplication::exit(0);
  // backup
  QWidget::hideEvent(event);
}