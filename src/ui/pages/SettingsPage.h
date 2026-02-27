#pragma once
#include <QWidget>
#include <QLineEdit>
#include <QSpinBox>
#include <QPushButton>

/**
 * @brief 设置页
 *
 * 职责：
 *  - 提供服务器地址和端口的配置表单
 *  - 通过 ConfigService 持久化保存
 */
class SettingsPage : public QWidget {
    Q_OBJECT

public:
    explicit SettingsPage(QWidget *parent = nullptr);

private slots:
    void onSaveClicked();

private:
    void initUI();
    void loadCurrentConfig() const;

    QLineEdit   *m_hostEdit = nullptr;
    QSpinBox    *m_portSpin = nullptr;
    QPushButton *m_saveBtn  = nullptr;
};

