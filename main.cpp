#include <QApplication>
#include "window.h"

int main(int argc, char *argv[]) {
    QApplication a(argc, argv);
    window w;
    w.resize(800, 600);
    w.setWindowTitle("Cantor Set Fractal");
    w.show();
    return a.exec();
}
