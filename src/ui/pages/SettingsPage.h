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
    /** @brief 校验并保存当前输入配置。 */
    void onSaveClicked();

private:
    void initUI();

    /** @brief 将当前配置快照回填到表单控件。 */
    void loadCurrentConfig() const;

    QLineEdit   *m_hostEdit = nullptr;
    QSpinBox    *m_portSpin = nullptr;
    QPushButton *m_saveBtn  = nullptr;
};

