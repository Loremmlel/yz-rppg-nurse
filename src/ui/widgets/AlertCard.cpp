#include "AlertCard.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStyle>

AlertCard::AlertCard(QWidget *parent) : QFrame(parent) {
    initUI();
}

void AlertCard::initUI() {
    setObjectName("alertItemInfo");

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(6);

    m_levelLabel = new QLabel(this);
    m_levelLabel->setObjectName("alertLevel");
    layout->addWidget(m_levelLabel);

    m_contentLabel = new QLabel(this);
    m_contentLabel->setObjectName("alertContent");
    m_contentLabel->setWordWrap(true);
    layout->addWidget(m_contentLabel);

    auto *actions = new QHBoxLayout();
    actions->addStretch();

    m_ackBtn = new QPushButton(QStringLiteral("确认"), this);
    m_ackBtn->setObjectName("alertActionButton");
    actions->addWidget(m_ackBtn);

    m_viewBtn = new QPushButton(QStringLiteral("查看"), this);
    m_viewBtn->setObjectName("alertActionButton");
    actions->addWidget(m_viewBtn);

    layout->addLayout(actions);
}

void AlertCard::setData(const Data &data) {
    applyLevelStyle(data.level);

    if (data.level == QStringLiteral("critical")) {
        m_levelLabel->setText(QStringLiteral("[危急]"));
    } else if (data.level == QStringLiteral("warning")) {
        m_levelLabel->setText(QStringLiteral("[警告]"));
    } else {
        m_levelLabel->setText(QStringLiteral("[提示]"));
    }

    m_contentLabel->setText(
        QStringLiteral("%1 | %2 | %3 | %4").arg(data.time, data.bedCode, data.message, data.value));
}

void AlertCard::applyLevelStyle(const QString &level) {
    if (level == QStringLiteral("critical")) {
        setObjectName("alertItemCritical");
    } else if (level == QStringLiteral("warning")) {
        setObjectName("alertItemWarning");
    } else {
        setObjectName("alertItemInfo");
    }

    style()->unpolish(this);
    style()->polish(this);
}

