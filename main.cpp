#include "config.h"
#include <LayerShellQt/window.h>
#include <QApplication>
#include <cstdlib>
#include <iostream>
#include <qprocess.h>
#include <qwidget.h>
#include <qwindow.h>
#include <radialwindow.h>
#include <stdio.h>
#include <string>

using namespace std;

int main(int argc, char *argv[]) {
  Config &config = Config::getInstance();
  printf("config path: %s\n", config._CONFIG_PATH.c_str());
  qputenv("QT_QPA_PLATFORM", "wayland");
  QApplication app(argc, argv);
  radialWindow window;
  window.gencards(config.options);
  window.show();
  return app.exec();
}