#include <QApplication>
#include <QDir>
#include "GraphWindow.hpp"

int main(int argc, char* argv[]){
    QApplication app(argc, argv);
    QDir::setCurrent(QStringLiteral(LAB_ROOT));

    GraphWindow window;
    window.resize(1280, 800);
    window.show();

    return app.exec();
}
