#include "HomePage.h"

#include <QHBoxLayout>
#include <QFrame>
#include <QDateTime>
#include <QResizeEvent>
#include <QJsonArray>
#include <QJsonDocument>
#include <QStyle>
#include <QDebug>
#include <algorithm>
#include "../../util/TimeFormatUtil.h"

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

    m_wsStatusLabel = new QLabel(QStringLiteral("WS 未连接"), topBar);
    m_wsStatusLabel->setObjectName("wsStatus");
    m_wsStatusLabel->setProperty("state", QStringLiteral("down"));
    topLayout->addWidget(m_wsStatusLabel);

    m_bellLabel = new QLabel(QStringLiteral("警报 0"), topBar);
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
    m_monitorGrid->setHorizontalSpacing(8);
    m_monitorGrid->setVerticalSpacing(8);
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

    renderAlarmCards();
    updateClock();
    setWsStatus(QStringLiteral("WS 连接中"), QStringLiteral("syncing"));
    m_clockTimer = new QTimer(this);
    m_clockTimer->setInterval(1000);
    connect(m_clockTimer, &QTimer::timeout, this, &HomePage::updateClock);
    m_clockTimer->start();

    // 病区切换信号
    connect(m_wardSelector, &QComboBox::currentTextChanged,
            this, [this](const QString &text) {
                if (!text.isEmpty()) {
                    m_currentWardCode = text;
                    m_currentWardVersion = -1;
                    m_realtimeByBedId.clear();
                    clearActiveAlarms();
                    setWsStatus(QStringLiteral("订阅中 %1").arg(text), QStringLiteral("syncing"));
                    emit wardChanged(text);
                }
            });
}

void HomePage::updateClock() {
    m_timeLabel->setText(QDateTime::currentDateTime().toString(QStringLiteral("当前时间 HH:mm:ss")));
}

void HomePage::setWsStatus(const QString &text, const QString &state) {
    if (!m_wsStatusLabel) {
        return;
    }
    m_wsStatusLabel->setText(text);
    if (m_wsStatusLabel->property("state").toString() != state) {
        m_wsStatusLabel->setProperty("state", state);
        m_wsStatusLabel->style()->unpolish(m_wsStatusLabel);
        m_wsStatusLabel->style()->polish(m_wsStatusLabel);
    }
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

    m_currentWardCode = wardCode;
    m_currentRooms = rooms;
    renderBedCards(m_currentRooms);
}

void HomePage::renderBedCards(const QVector<Room> &rooms) {
    m_bedCardsById.clear();
    m_baseBedsById.clear();
    m_bedDisplayById.clear();

    // 清除旧卡片
    while (m_monitorGrid->count() > 0) {
        auto *item = m_monitorGrid->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    m_monitorCards.clear();

    constexpr int kCardWidth = 240;
    int cardIndex = 0;
    int columns = 1;
    const int availableWidth = m_monitorScrollArea->viewport()->width();
    const int horizontalSpacing = m_monitorGrid->horizontalSpacing();

    if (availableWidth > 0) {
        columns = qMax(1, (availableWidth + horizontalSpacing)
            / (kCardWidth + horizontalSpacing));
    }

    for (const auto &room : rooms) {
        for (const auto &bed : room.beds) {
            m_baseBedsById.insert(bed.id, bed);
            m_bedDisplayById.insert(bed.id, QStringLiteral("%1-%2").arg(room.roomNo, bed.bedNo));
            auto *card = buildBedCard(room.roomNo, bed);
            m_monitorGrid->addWidget(
                card,
                cardIndex / columns,
                cardIndex % columns,
                Qt::AlignLeft | Qt::AlignTop);
            m_monitorCards.append(card);
            m_bedCardsById.insert(bed.id, card);
            ++cardIndex;
        }
    }

    if (cardIndex == 0 && m_emptyHint) {
        m_emptyHint->setText(QStringLiteral("当前病区暂无病房数据"));
        m_monitorGrid->addWidget(m_emptyHint, 0, 0, 1, columns);
    }
}

BedCard *HomePage::buildBedCard(const QString &roomNo, const Bed &bed) {
    auto *card = new BedCard(m_monitorContent);
    card->setRoomNo(roomNo);

    const Bed merged = mergeRealtime(bed);
    card->setData(merged);

    const auto realtimeIt = m_realtimeByBedId.constFind(bed.id);
    if (realtimeIt != m_realtimeByBedId.constEnd() && !realtimeIt->eventTime.isEmpty()) {
        card->setRealtimeHint(QStringLiteral("更新时间 %1")
            .arg(util::formatIso8601ToLocalTime(realtimeIt->eventTime)));
    }
    return card;
}

Bed HomePage::mergeRealtime(const Bed &baseBed) const {
    Bed merged = baseBed;
    const auto it = m_realtimeByBedId.constFind(baseBed.id);
    if (it != m_realtimeByBedId.constEnd()) {
        if (it->hr >= 0.0) {
            merged.hr = it->hr;
        }
        if (it->sqi >= 0.0) {
            merged.sqi = it->sqi;
            merged.hrv = it->sqi;
        }
    }
    return merged;
}

void HomePage::applyRealtimeToVisibleBeds(const QVector<long long> &changedBedIds) const {
    for (const long long bedId : changedBedIds) {
        const auto cardIt = m_bedCardsById.constFind(bedId);
        const auto baseIt = m_baseBedsById.constFind(bedId);
        if (cardIt == m_bedCardsById.constEnd() || baseIt == m_baseBedsById.constEnd()) {
            continue;
        }

        BedCard *card = cardIt.value();
        const Bed merged = mergeRealtime(baseIt.value());
        card->setData(merged);

        const auto realtimeIt = m_realtimeByBedId.constFind(bedId);
        if (realtimeIt != m_realtimeByBedId.constEnd() && !realtimeIt->eventTime.isEmpty()) {
            card->setRealtimeHint(QStringLiteral("更新时间 %1")
                .arg(util::formatIso8601ToLocalTime(realtimeIt->eventTime)));
        } else {
            card->setRealtimeHint(QStringLiteral("暂无实时数据"));
        }
    }
}

void HomePage::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);

    if (!m_currentRooms.isEmpty() && m_monitorGrid) {
        renderBedCards(m_currentRooms);
    }
}

void HomePage::onNetworkError(const QString &message) {
    setWsStatus(QStringLiteral("WS 异常"), QStringLiteral("error"));
    qWarning() << "[HomePage]" << message;
}

void HomePage::onWsConnected() {
    setWsStatus(QStringLiteral("WS 已连接"), QStringLiteral("up"));
}

void HomePage::onWsDisconnected() {
    setWsStatus(QStringLiteral("WS 已断开，重连中"), QStringLiteral("down"));
    // 清空活跃告警，避免重连后残留旧状态。
    clearActiveAlarms();
}

void HomePage::onWsTextMessage(const QString &message) {
    const QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8());
    if (!doc.isObject()) {
        return;
    }

    const QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("subscribed")) {
        const QString wardCode = obj.value(QStringLiteral("wardCode")).toString();
        if (wardCode == m_currentWardCode) {
            setWsStatus(QStringLiteral("已订阅 %1").arg(wardCode), QStringLiteral("syncing"));
        }
        return;
    }
    if (type == QStringLiteral("snapshot")) {
        handleSnapshot(obj);
        return;
    }
    if (type == QStringLiteral("vitals.batch_update")) {
        handleBatchUpdate(obj);
        return;
    }
    if (type == QStringLiteral("alarm.trigger")) {
        handleAlarmTrigger(obj);
        return;
    }
    if (type == QStringLiteral("alarm.resolve")) {
        handleAlarmResolve(obj);
        return;
    }
    if (type == QStringLiteral("error")) {
        const QString code = obj.value(QStringLiteral("code")).toString();
        const QString err = obj.value(QStringLiteral("message")).toString();
        onNetworkError(QStringLiteral("%1: %2").arg(code, err));
        return;
    }
    if (type == QStringLiteral("pong")) {
        return;
    }
}

void HomePage::handleSnapshot(const QJsonObject &obj) {
    const QString wardCode = obj.value(QStringLiteral("wardCode")).toString();
    if (wardCode != m_currentWardCode) {
        return;
    }

    m_currentWardVersion = static_cast<qint64>(obj.value(QStringLiteral("version")).toDouble(-1));
    m_realtimeByBedId.clear();

    QVector<long long> changedBedIds;
    const QJsonArray patients = obj.value(QStringLiteral("patients")).toArray();
    changedBedIds.reserve(patients.size());
    for (const auto &value : patients) {
        const QJsonObject p = value.toObject();
        const long long bedId = static_cast<long long>(p.value(QStringLiteral("bedId")).toDouble());
        RealtimeVitals v;
        v.hr = p.value(QStringLiteral("hr")).toDouble(-1.0);
        v.sqi = p.value(QStringLiteral("sqi")).toDouble(-1.0);
        v.eventTime = p.value(QStringLiteral("eventTime")).toString();
        m_realtimeByBedId.insert(bedId, v);
        changedBedIds.append(bedId);
    }

    applyRealtimeToVisibleBeds(changedBedIds);
    setWsStatus(QStringLiteral("实时中 v%1").arg(m_currentWardVersion), QStringLiteral("up"));
}

void HomePage::handleBatchUpdate(const QJsonObject &obj) {
    const QString wardCode = obj.value(QStringLiteral("wardCode")).toString();
    if (wardCode != m_currentWardCode) {
        return;
    }

    const qint64 fromVersion = static_cast<qint64>(obj.value(QStringLiteral("fromVersion")).toDouble(-1));
    const qint64 toVersion = static_cast<qint64>(obj.value(QStringLiteral("toVersion")).toDouble(-1));
    if (m_currentWardVersion >= 0 && fromVersion >= 0 && m_currentWardVersion + 1 != fromVersion) {
        setWsStatus(QStringLiteral("版本断档，正在重订阅"), QStringLiteral("error"));
        emit wardChanged(m_currentWardCode);
        return;
    }

    QVector<long long> changedBedIds;
    const QJsonArray updates = obj.value(QStringLiteral("updates")).toArray();
    changedBedIds.reserve(updates.size());
    for (const auto &value : updates) {
        const QJsonObject u = value.toObject();
        const long long bedId = static_cast<long long>(u.value(QStringLiteral("bedId")).toDouble());
        RealtimeVitals v = m_realtimeByBedId.value(bedId);
        if (u.contains(QStringLiteral("hr")) && !u.value(QStringLiteral("hr")).isNull()) {
            v.hr = u.value(QStringLiteral("hr")).toDouble(-1.0);
        }
        if (u.contains(QStringLiteral("sqi")) && !u.value(QStringLiteral("sqi")).isNull()) {
            v.sqi = u.value(QStringLiteral("sqi")).toDouble(-1.0);
        }
        v.eventTime = u.value(QStringLiteral("eventTime")).toString();
        m_realtimeByBedId.insert(bedId, v);
        changedBedIds.append(bedId);
    }

    if (toVersion >= 0) {
        m_currentWardVersion = toVersion;
    }
    applyRealtimeToVisibleBeds(changedBedIds);
}

void HomePage::handleAlarmTrigger(const QJsonObject &obj) {
    const QString wardCode = obj.value(QStringLiteral("wardCode")).toString();
    if (wardCode != m_currentWardCode) {
        return;
    }

    const QString key = buildAlarmKey(obj);
    const QString type = obj.value(QStringLiteral("type")).toString();
    const QString timestamp = obj.value(QStringLiteral("timestamp")).toString();
    if (key.isEmpty() || type.isEmpty() || timestamp.isEmpty()) {
        return;
    }

    const QString fingerprint = buildAlarmFingerprint(key, type, timestamp);
    if (m_seenAlarmFingerprints.contains(fingerprint)) {
        return;
    }
    m_seenAlarmFingerprints.insert(fingerprint);

    AlarmItem item;
    item.key = key;
    item.type = type;
    item.wardCode = wardCode;
    item.bedId = static_cast<long long>(obj.value(QStringLiteral("bedId")).toDouble());
    item.alarmType = obj.value(QStringLiteral("alarmType")).toString();
    item.message = obj.value(QStringLiteral("message")).toString();
    item.timestamp = timestamp;
    m_activeAlarmsByKey.insert(key, item);
    renderAlarmCards();
}

void HomePage::handleAlarmResolve(const QJsonObject &obj) {
    const QString wardCode = obj.value(QStringLiteral("wardCode")).toString();
    if (wardCode != m_currentWardCode) {
        return;
    }

    const QString key = buildAlarmKey(obj);
    const QString type = obj.value(QStringLiteral("type")).toString();
    const QString timestamp = obj.value(QStringLiteral("timestamp")).toString();
    if (key.isEmpty() || type.isEmpty() || timestamp.isEmpty()) {
        return;
    }

    const QString fingerprint = buildAlarmFingerprint(key, type, timestamp);
    if (m_seenAlarmFingerprints.contains(fingerprint)) {
        return;
    }
    m_seenAlarmFingerprints.insert(fingerprint);

    m_activeAlarmsByKey.remove(key);
    renderAlarmCards();
}

void HomePage::clearAlertCards() {
    while (m_alertListLayout->count() > 0) {
        auto *item = m_alertListLayout->takeAt(0);
        if (item->widget()) {
            item->widget()->deleteLater();
        }
        delete item;
    }
    m_alertCards.clear();
}

void HomePage::renderAlarmCards() {
    clearAlertCards();

    if (m_activeAlarmsByKey.isEmpty()) {
        auto *emptyHint = new QLabel(QStringLiteral("当前无活跃警报"), m_alertListContainer);
        emptyHint->setObjectName("emptyHint");
        emptyHint->setAlignment(Qt::AlignCenter);
        m_alertListLayout->addWidget(emptyHint);
        m_alertListLayout->addStretch();
        m_bellLabel->setText(QStringLiteral("警报 0"));
        return;
    }

    QVector<AlarmItem> items = m_activeAlarmsByKey.values();
    std::sort(items.begin(), items.end(), [](const AlarmItem &lhs, const AlarmItem &rhs) {
        return lhs.timestamp > rhs.timestamp;
    });

    for (const AlarmItem &alarm : items) {
        AlertCard::Data data;
        data.level = alarmLevelForType(alarm.type, alarm.alarmType);
        data.title = QStringLiteral("%1 | %2")
            .arg(bedDisplayCode(alarm.bedId), alarmTypeDisplayName(alarm.alarmType));
        data.detail = QStringLiteral("%1 | %2")
            .arg(util::formatIso8601ToLocalTime(alarm.timestamp, QStringLiteral("yyyy-MM-dd HH:mm:ss")),
                 alarm.message);

        auto *card = new AlertCard(m_alertListContainer);
        card->setData(data);
        m_alertListLayout->addWidget(card);
        m_alertCards.append(card);
    }

    m_alertListLayout->addStretch();
    m_bellLabel->setText(QStringLiteral("警报 %1").arg(items.size()));
}

void HomePage::clearActiveAlarms() {
    m_activeAlarmsByKey.clear();
    m_seenAlarmFingerprints.clear();
    renderAlarmCards();
}

QString HomePage::buildAlarmKey(const QJsonObject &obj) const {
    if (obj.contains(QStringLiteral("alarmEventId")) && !obj.value(QStringLiteral("alarmEventId")).isNull()) {
        return QStringLiteral("id:%1").arg(static_cast<qlonglong>(obj.value(QStringLiteral("alarmEventId")).toDouble()));
    }
    const QString alarmType = obj.value(QStringLiteral("alarmType")).toString();
    if (alarmType.isEmpty()) {
        return {};
    }

    if (!obj.contains(QStringLiteral("bedId")) || obj.value(QStringLiteral("bedId")).isNull()) {
        return {};
    }
    const qlonglong bedId = static_cast<qlonglong>(obj.value(QStringLiteral("bedId")).toDouble(-1));
    if (bedId < 0) {
        return {};
    }
    return QStringLiteral("fallback:%1:%2").arg(bedId).arg(alarmType);
}

QString HomePage::buildAlarmFingerprint(const QString &key, const QString &type, const QString &timestamp) const {
    return QStringLiteral("%1|%2|%3").arg(key, type, timestamp);
}

QString HomePage::alarmLevelForType(const QString &type, const QString &alarmType) const {
    if (type == QStringLiteral("alarm.resolve")) {
        return QStringLiteral("info");
    }
    if (alarmType == QStringLiteral("LOW_SQI")) {
        return QStringLiteral("warning");
    }
    return QStringLiteral("critical");
}

QString HomePage::alarmTypeDisplayName(const QString &alarmType) const {
    if (alarmType == QStringLiteral("TACHYCARDIA")) {
        return QStringLiteral("心动过速");
    }
    if (alarmType == QStringLiteral("BRADYCARDIA")) {
        return QStringLiteral("心动过缓");
    }
    if (alarmType == QStringLiteral("LOW_SQI")) {
        return QStringLiteral("信号质量差");
    }
    if (alarmType == QStringLiteral("DEVICE_OFFLINE")) {
        return QStringLiteral("设备离线");
    }
    return alarmType;
}

QString HomePage::bedDisplayCode(long long bedId) const {
    const auto it = m_bedDisplayById.constFind(bedId);
    if (it != m_bedDisplayById.constEnd()) {
        return it.value();
    }
    return QStringLiteral("%1床").arg(bedId);
}


