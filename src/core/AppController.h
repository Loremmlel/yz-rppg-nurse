#pragma once
#include <QObject>
#include <memory>

#include "../service/WardService.h"

class MainWindow;

/**
 * @brief 应用控制器
 *
 * 职责：
 *  - 组装并管理 Service / UI 生命周期
 *  - 将服务层信号连接到 UI 层槽函数
 *  - 作为中介者，隔离各 Service 之间的直接依赖
 */
class AppController : public QObject {
    Q_OBJECT

public:
    explicit AppController(QObject *parent = nullptr);

    ~AppController() override;

    /**
     * @brief 启动应用：建立信号连接并展示主窗口
     */
    void start();

private:
    void init();

    std::unique_ptr<MainWindow>  m_mainWindow;
    std::unique_ptr<WardService> m_wardService;
};

