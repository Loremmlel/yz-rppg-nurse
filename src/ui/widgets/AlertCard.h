#pragma once
#include <QFrame>
#include <QLabel>
#include <QPushButton>

/**
 * @brief 警报卡片组件
 *
 * 以统一样式展示一条警报，支持危急/警告/提示三种级别。
 */
class AlertCard : public QFrame {
    Q_OBJECT

public:
    struct Data {
        QString level;
        QString time;
        QString bedCode;
        QString message;
        QString value;
    };

    explicit AlertCard(QWidget *parent = nullptr);

    /**
     * @brief 用警报数据刷新卡片内容
     */
    void setData(const Data &data);

private:
    void initUI();
    void applyLevelStyle(const QString &level);

    QLabel *m_levelLabel = nullptr;
    QLabel *m_contentLabel = nullptr;
    QPushButton *m_ackBtn = nullptr;
    QPushButton *m_viewBtn = nullptr;
};

