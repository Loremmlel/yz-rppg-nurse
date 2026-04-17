#include "AlertCard.h"

#include <QVBoxLayout>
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

    m_titleLabel = new QLabel(this);
    m_titleLabel->setObjectName("monitorMetric");
    m_titleLabel->setWordWrap(true);
    layout->addWidget(m_titleLabel);

    m_contentLabel = new QLabel(this);
    m_contentLabel->setObjectName("alertContent");
    m_contentLabel->setWordWrap(true);
    layout->addWidget(m_contentLabel);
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

    m_titleLabel->setText(data.title);
    m_contentLabel->setText(data.detail);
}

void AlertCard::applyLevelStyle(const QString &level) {
    if (level == QStringLiteral("critical")) {
        setObjectName("alertItemCritical");
    } else if (level == QStringLiteral("warning")) {
        setObjectName("alertItemWarning");
    } else {
        setObjectName("alertItemInfo");
    }

    // 动态切换 objectName 后手动刷新，确保 QSS 立即生效。
    style()->unpolish(this);
    style()->polish(this);
}

