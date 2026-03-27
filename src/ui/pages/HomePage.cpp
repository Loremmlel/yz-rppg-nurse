#include "HomePage.h"

#include <QHBoxLayout>
#include <QFrame>
#include <QDateTime>
#include <QResizeEvent>

HomePage::HomePage(QWidget *parent) : QWidget(parent) {
    initUI();
}

void HomePage::initUI() {
    auto *pageLayout = new QVBoxLayout();
    setLayout(pageLayout);
    pageLayout->setContentsMargins(16, 16, 16, 16);
    pageLayout->setSpacing(12);

    // ——— 顶部状态栏 ———
    auto *topBar = new QFrame(this);
    topBar->setObjectName("homeTopBar");
    topBar->setFixedHeight(60);
    auto *topLayout = new QHBoxLayout(topBar);
    topLayout->setContentsMargins(12, 8, 12, 8);
    topLayout->setSpacing(12);

    auto *logoLabel = new QLabel(QStringLiteral("rPPG 护士站"), topBar);
    logoLabel->setObjectName("homeLogo");
    topLayout->addWidget(logoLabel);

    auto *wardLabel = new QLabel(QStringLiteral("病区"), topBar);
    wardLabel->setObjectName("homeMetaLabel");
    topLayout->addWidget(wardLabel);

    m_wardSelector = new QComboBox(topBar);
    m_wardSelector->setObjectName("wardSelector");
    m_wardSelector->setPlaceholderText(QStringLiteral("选择病区..."));
    topLayout->addWidget(m_wardSelector);

    m_timeLabel = new QLabel(topBar);
    m_timeLabel->setObjectName("homeTime");
    topLayout->addWidget(m_timeLabel);

    auto *wsStatusLabel = new QLabel(QStringLiteral("WS 已连接"), topBar);
    wsStatusLabel->setObjectName("wsStatus");
    topLayout->addWidget(wsStatusLabel);

    m_bellLabel = new QLabel(QStringLiteral("警报 3"), topBar);
    m_bellLabel->setObjectName("alarmBadge");
    topLayout->addWidget(m_bellLabel);
    topLayout->addStretch();

    pageLayout->addWidget(topBar);

    // ——— 主体分栏（左：床位监视，右：警报中心） ———
    auto *bodyLayout = new QHBoxLayout();
    bodyLayout->setContentsMargins(0, 0, 0, 0);
    bodyLayout->setSpacing(12);

    auto *monitorPanel = new QFrame(this);
    monitorPanel->setObjectName("monitorPanel");
    auto *monitorLayout = new QVBoxLayout(monitorPanel);
    monitorLayout->setContentsMargins(12, 12, 12, 12);
    monitorLayout->setSpacing(10);

    auto *monitorTitle = new QLabel(QStringLiteral("床位监视区"), monitorPanel);
    monitorTitle->setObjectName("panelTitle");
    monitorLayout->addWidget(monitorTitle);

    m_monitorScrollArea = new QScrollArea(monitorPanel);
    m_monitorScrollArea->setObjectName("monitorScrollArea");
    m_monitorScrollArea->setWidgetResizable(true);
    m_monitorScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);

    m_monitorContent = new QWidget();
    m_monitorContent->setObjectName("monitorContent");
    m_monitorGrid = new QGridLayout(m_monitorContent);
    m_monitorGrid->setContentsMargins(0, 0, 0, 0);
    m_monitorGrid->setHorizontalSpacing(6);
    m_monitorGrid->setVerticalSpacing(6);
    m_monitorGrid->setAlignment(Qt::AlignLeft | Qt::AlignTop);

    m_emptyHint = new QLabel(QStringLiteral("请选择病区，或等待数据加载..."), m_monitorContent);
    m_emptyHint->setObjectName("emptyHint");
    m_emptyHint->setAlignment(Qt::AlignCenter);
    m_monitorGrid->addWidget(m_emptyHint, 0, 0, 1, 3);

    m_monitorScrollArea->setWidget(m_monitorContent);
    monitorLayout->addWidget(m_monitorScrollArea);

    auto *alertPanel = new QFrame(this);
    alertPanel->setObjectName("alertPanel");
    auto *alertLayout = new QVBoxLayout(alertPanel);
    alertLayout->setContentsMargins(12, 12, 12, 12);
    alertLayout->setSpacing(10);

    auto *alertHeader = new QHBoxLayout();
    auto *alertTitle = new QLabel(QStringLiteral("警报中心"), alertPanel);
    alertTitle->setObjectName("panelTitle");
    alertHeader->addWidget(alertTitle);
    alertHeader->addStretch();

    auto *ackAllBtn = new QPushButton(QStringLiteral("全部确认"), alertPanel);
    ackAllBtn->setObjectName("panelActionButton");
    alertHeader->addWidget(ackAllBtn);

    auto *muteBtn = new QPushButton(QStringLiteral("静音"), alertPanel);
    muteBtn->setObjectName("panelActionButton");
    alertHeader->addWidget(muteBtn);
    alertLayout->addLayout(alertHeader);

    m_alertListContainer = new QWidget(alertPanel);
    m_alertListContainer->setObjectName("alertListContainer");
    m_alertListLayout = new QVBoxLayout(m_alertListContainer);
    m_alertListLayout->setContentsMargins(0, 0, 0, 0);
    m_alertListLayout->setSpacing(10);

    auto *alertScrollArea = new QScrollArea(alertPanel);
    alertScrollArea->setObjectName("alertScrollArea");
    alertScrollArea->setWidgetResizable(true);
    alertScrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    alertScrollArea->setWidget(m_alertListContainer);
    alertLayout->addWidget(alertScrollArea);

    bodyLayout->addWidget(monitorPanel, 3);
    bodyLayout->addWidget(alertPanel, 1);
    pageLayout->addLayout(bodyLayout, 1);

    renderMockAlerts();
    updateClock();
    m_clockTimer = new QTimer(this);
    m_clockTimer->setInterval(1000);
    connect(m_clockTimer, &QTimer::timeout, this, &HomePage::updateClock);
    m_clockTimer->start();

    // 病区切换信号
    connect(m_wardSelector, &QComboBox::currentTextChanged,
            this, [this](const QString &text) {
                if (!text.isEmpty()) {
                    emit wardChanged(text);
                }
            });
}

void HomePage::updateClock() {
    m_timeLabel->setText(QDateTime::currentDateTime().toString(QStringLiteral("当前时间 HH:mm:ss")));
}

void HomePage::onWardListReady(const QStringList &wardCodes) {
    // 保留当前选中项（如果仍然存在于新列表中）
    const auto previousCode = m_wardSelector->currentText();

    m_wardSelector->blockSignals(true);
    m_wardSelector->clear();
    m_wardSelector->addItems(wardCodes);

    const int idx = m_wardSelector->findText(previousCode);
    if (idx >= 0) {
        m_wardSelector->setCurrentIndex(idx);
    } else if (!wardCodes.isEmpty()) {
        // 默认选第一个，并触发加载
        m_wardSelector->setCurrentIndex(0);
    }
    m_wardSelector->blockSignals(false);

    // 手动触发一次加载
    if (m_wardSelector->currentIndex() >= 0) {
        emit wardChanged(m_wardSelector->currentText());
    }
}

void HomePage::onRoomsReady(const QString &wardCode, const QVector<Room> &rooms) {
    // 仅更新当前选中病区的数据
    if (wardCode != m_wardSelector->currentText()) {
        return;
    }

    m_currentRooms = rooms;
    renderBedCards(m_currentRooms);
}

void HomePage::renderBedCards(const QVector<Room> &rooms) {
    // 清除旧卡片
    while (m_monitorGrid->count() > 0) {
        auto *item = m_monitorGrid->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    m_monitorCards.clear();

    int cardIndex = 0;
    int columns = 1;
    int preferredCardWidth = 0;
    const int availableWidth = m_monitorScrollArea->viewport()->width();
    const int horizontalSpacing = m_monitorGrid->horizontalSpacing();

    for (const auto &room : rooms) {
        for (const auto &bed : room.beds) {
            auto *card = buildBedCard(room.roomNo, bed);
            if (preferredCardWidth <= 0) {
                preferredCardWidth = card->sizeHint().width();
                columns = qMax(1, (availableWidth + horizontalSpacing)
                    / (preferredCardWidth + horizontalSpacing));
            }
            m_monitorGrid->addWidget(
                card,
                cardIndex / columns,
                cardIndex % columns,
                Qt::AlignLeft | Qt::AlignTop);
            m_monitorCards.append(card);
            ++cardIndex;
        }
    }

    if (cardIndex == 0 && m_emptyHint) {
        m_emptyHint->setText(QStringLiteral("当前病区暂无病房数据"));
        m_monitorGrid->addWidget(m_emptyHint, 0, 0, 1, columns);
    }
}

QFrame *HomePage::buildBedCard(const QString &roomNo, const Bed &bed) {
    auto *card = new QFrame(m_monitorContent);
    card->setFixedSize(240, 150);

    QString level = QStringLiteral("normal");
    if (bed.status == BedStatus::Empty) {
        level = QStringLiteral("empty");
    } else if (bed.hr >= 110.0) {
        level = QStringLiteral("critical");
    } else if (bed.hrv >= 0.0 && bed.hrv < 0.6) {
        level = QStringLiteral("warning");
    }
    if (level == QStringLiteral("empty")) {
        card->setObjectName("monitorBedCardEmpty");
    } else if (level == QStringLiteral("critical")) {
        card->setObjectName("monitorBedCardCritical");
    } else if (level == QStringLiteral("warning")) {
        card->setObjectName("monitorBedCardWarning");
    } else {
        card->setObjectName("monitorBedCard");
    }

    auto *layout = new QVBoxLayout(card);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(6);

    auto *bedLabel = new QLabel(QStringLiteral("%1-%2").arg(roomNo, bed.bedNo), card);
    bedLabel->setObjectName("monitorBedNo");
    layout->addWidget(bedLabel);

    if (bed.status == BedStatus::Empty || !bed.currentPatient.has_value()) {
        auto *statusLabel = new QLabel(QStringLiteral("状态: 空床"), card);
        statusLabel->setObjectName("monitorPatient");
        layout->addWidget(statusLabel);
    } else {
        auto *patientLabel = new QLabel(
            QStringLiteral("患者: %1").arg(bed.currentPatient->name), card);
        patientLabel->setObjectName("monitorPatient");
        layout->addWidget(patientLabel);

        const QString hrText = bed.hr >= 0.0
            ? QStringLiteral("HR: %1").arg(static_cast<int>(bed.hr))
            : QStringLiteral("HR: --");
        auto *hrLabel = new QLabel(hrText, card);
        hrLabel->setObjectName("monitorMetric");
        layout->addWidget(hrLabel);

        const QString sqiText = bed.hrv >= 0.0
            ? QStringLiteral("SQI: %1").arg(QString::number(bed.hrv, 'f', 2))
            : QStringLiteral("SQI: --");
        auto *sqiLabel = new QLabel(sqiText, card);
        sqiLabel->setObjectName("monitorMetric");
        layout->addWidget(sqiLabel);
    }

    layout->addStretch();
    return card;
}

void HomePage::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);

    if (!m_currentRooms.isEmpty() && m_monitorGrid) {
        renderBedCards(m_currentRooms);
    }
}

void HomePage::onNetworkError(const QString &message) {
    Q_UNUSED(message);
    // 主页阶段使用硬编码演示数据，不在右侧覆盖警报面板。
}

void HomePage::renderMockAlerts() {
    while (m_alertListLayout->count() > 0) {
        auto *item = m_alertListLayout->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    m_alertCards.clear();

    const QVector<AlertCard::Data> alerts = {
        {QStringLiteral("critical"), QStringLiteral("10:05:30"), QStringLiteral("101-1"), QStringLiteral("心率过高"), QStringLiteral("120 bpm")},
        {QStringLiteral("warning"), QStringLiteral("10:04:10"), QStringLiteral("102-2"), QStringLiteral("信号质量低"), QStringLiteral("0.40")},
        {QStringLiteral("info"), QStringLiteral("09:58:00"), QStringLiteral("101-1"), QStringLiteral("恢复正常"), QStringLiteral("82 bpm")}
    };

    for (const auto &alert : alerts) {
        auto *card = new AlertCard(m_alertListContainer);
        card->setData(alert);
        m_alertListLayout->addWidget(card);
        m_alertCards.append(card);
    }
    m_alertListLayout->addStretch();
    m_bellLabel->setText(QStringLiteral("警报 %1").arg(alerts.size()));
}


