#include <QApplication>

#include "ui/MainWindow.h"
#include "core/AppController.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("rPPG NurseStation"));

    MainWindow mainWindow;
    AppController controller(&mainWindow);
    controller.init();

    mainWindow.show();
    return QApplication::exec();
}
