#pragma once
#include <QFrame>
#include <QLabel>
#include <QVector>

#include "BedCard.h"
#include "../../model/Room.h"

/**
 * @brief 病房卡片组件
 *
 * 以卡片形式显示一个病房及其下属床位。
 * 内部使用 FlowLayout 风格的 QGridLayout 排列 BedCard。
 */
class RoomCard : public QFrame {
    Q_OBJECT

public:
    explicit RoomCard(QWidget *parent = nullptr);

    /**
     * @brief 用病房数据刷新卡片内容（会清除旧的 BedCard 并重建）
     */
    void setData(const Room &room);

private:
    /** @brief 初始化病房卡片布局。 */
    void initUI();

    QLabel              *m_titleLabel    = nullptr;
    QLabel              *m_bedCountLabel = nullptr;
    QLayout             *m_bedLayout     = nullptr;
    QVector<BedCard *>   m_bedCards;
};

