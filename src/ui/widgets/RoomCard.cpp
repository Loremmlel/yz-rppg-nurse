#include "RoomCard.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>

RoomCard::RoomCard(QWidget *parent) : QFrame(parent) {
    setObjectName("roomCard");
    initUI();
}

void RoomCard::initUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(12);

    // —— 标题行 ——
    auto *headerRow = new QHBoxLayout();

    m_titleLabel = new QLabel(this);
    m_titleLabel->setObjectName("roomTitle");

    m_bedCountLabel = new QLabel(this);
    m_bedCountLabel->setObjectName("roomBedCount");

    headerRow->addWidget(m_titleLabel);
    headerRow->addStretch();
    headerRow->addWidget(m_bedCountLabel);
    mainLayout->addLayout(headerRow);

    // —— 床位网格容器 ——
    auto *bedGrid = new QGridLayout();
    bedGrid->setSpacing(12);
    m_bedLayout = bedGrid;
    mainLayout->addLayout(bedGrid);
}

void RoomCard::setData(const Room &room) {
    m_titleLabel->setText(QStringLiteral("病房 %1").arg(room.roomNo));
    m_bedCountLabel->setText(
        QStringLiteral("%1 张床位").arg(room.beds.size()));

    // Room 数据以全量刷新为主，先清理旧卡片可避免增删床位后的布局残留。
    for (auto *card : m_bedCards) {
        m_bedLayout->removeWidget(card);
        card->deleteLater();
    }
    m_bedCards.clear();

    // 每行最多放 4 张床位卡片
    constexpr int columns = 4;
    auto *grid = qobject_cast<QGridLayout *>(m_bedLayout);

    for (int i = 0; i < room.beds.size(); ++i) {
        auto *card = new BedCard(this);
        card->setData(room.beds[i]);
        grid->addWidget(card, i / columns, i % columns);
        m_bedCards.append(card);
    }
}

