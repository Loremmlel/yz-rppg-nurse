#pragma once
#include <QObject>
#include <QNetworkAccessManager>
#include <memory>

#include "../service/WardService.h"

class MainWindow;

/**
 * @brief 应用控制器
 *
 * 职责：
 *  - 持有网络管理器和数据服务
 *  - 将服务层信号连接到 UI 层槽函数
 *  - 应用启动后的初始化逻辑
 */
class AppController : public QObject {
    Q_OBJECT

public:
    explicit AppController(MainWindow *mainWindow, QObject *parent = nullptr);

    /**
     * @brief 初始化控制器：建立信号连接，触发首次数据加载
     */
    void init();

private:
    MainWindow                            *m_mainWindow;
    std::unique_ptr<QNetworkAccessManager> m_nam;
    std::unique_ptr<WardService>           m_wardService;
};

