#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    // 开启高 DPI 支持（对应原代码中的 SetProcessDpiAwareness）
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);

    QApplication a(argc, argv);
    MainWindow w;
    w.show();
    return a.exec();
}
