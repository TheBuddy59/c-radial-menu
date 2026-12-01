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
Config &config = Config::getInstance();
int main(int argc, char *argv[]) {
  for (int i = 1; i < argc; ++i) {
    string arg = argv[i];

    if (arg == "--version" || arg == "-v") {
      cout << "Radial App v0.4" << endl;
      return 0; // Exit early before QApplication is created
    } else if (arg == "--help" || arg == "-h") {
      cout << "Usage: ./crmenu [--version] [--help] [--add] [--remove]" << endl;
      return 0;
    } else if (arg == "--add" || arg == "-a") {
      config.interactiveAdd();
      return 0; // Exit cleanly without launching Wayland/Qt
    } else if (arg == "--remove" || arg == "-r") {
      config.interactiveRemove();
      return 0;
    }
  }
  printf("config path: %s\n", config._CONFIG_PATH.c_str());
  qputenv("QT_QPA_PLATFORM", "wayland");
  QApplication app(argc, argv);
  radialWindow window;
  window.gencards(config.options);
  window.show();
  return app.exec();
}