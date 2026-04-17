#include <QApplication>

#include "core/AppController.h"
#include "util/StyleLoader.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("rPPG NurseStation"));

    // 多份 QSS 按顺序合并，后加载文件可覆盖前面的通用样式。
    app.setStyleSheet(StyleLoader::loadMultiple({
        QStringLiteral(":/styles/global.qss"),
        QStringLiteral(":/styles/main_window.qss"),
        QStringLiteral(":/styles/home.qss"),
        QStringLiteral(":/styles/settings.qss")
    }));

    // 通过控制器装配 Service/UI 并启动主窗口。
    AppController controller;
    controller.start();

    return QApplication::exec();
}
