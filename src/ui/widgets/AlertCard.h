#pragma once
#include <QFrame>
#include <QLabel>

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
        QString title;
        QString detail;
    };

    explicit AlertCard(QWidget *parent = nullptr);

    /**
     * @brief 用警报数据刷新卡片内容
     */
    void setData(const Data &data);

private:
    void initUI();

    /**
     * @brief 根据警报级别设置动态样式。
     */
    void applyLevelStyle(const QString &level);

    QLabel *m_levelLabel = nullptr;
    QLabel *m_titleLabel = nullptr;
    QLabel *m_contentLabel = nullptr;
};

