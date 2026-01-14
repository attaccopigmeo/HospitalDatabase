#include <QApplication>
#include "mainwindow.h"

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    MainWindow w;
    if (!w.connectToDb()) {
        return -1; // ошибка подключения
    }
    w.show();
    return a.exec();
}
