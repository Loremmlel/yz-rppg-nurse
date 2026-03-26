#include <QApplication>

#include "core/AppController.h"
#include "util/StyleLoader.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("rPPG NurseStation"));

    app.setStyleSheet(StyleLoader::loadMultiple({
        QStringLiteral(":/styles/global.qss"),
        QStringLiteral(":/styles/main_window.qss"),
        QStringLiteral(":/styles/home.qss"),
        QStringLiteral(":/styles/settings.qss")
    }));

    AppController controller;
    controller.start();

    return QApplication::exec();
}
