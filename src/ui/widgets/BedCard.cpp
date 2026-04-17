#include "BedCard.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStyle>
#include <QLocale>

BedCard::BedCard(QWidget *parent) : QFrame(parent) {
    setObjectName("bedCard");
    setProperty("severity", QStringLiteral("normal"));
    setFixedWidth(240);
    setMinimumHeight(212);
    initUI();
}

void BedCard::setRoomNo(const QString &roomNo) {
    m_roomNo = roomNo;
}

void BedCard::initUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(8, 8, 8, 8);
    mainLayout->setSpacing(4);

    m_locationLabel = new QLabel(this);
    m_locationLabel->setObjectName("monitorBedNo");
    mainLayout->addWidget(m_locationLabel);

    // 顶部行：床位号 + 状态标签
    auto *topRow = new QHBoxLayout();
    m_bedNoLabel = new QLabel(this);
    m_bedNoLabel->setObjectName("bedNo");

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName("bedStatusUnknown");
    m_statusLabel->setAlignment(Qt::AlignCenter);
    m_statusLabel->setFixedWidth(56);

    topRow->addWidget(m_bedNoLabel);
    topRow->addStretch();
    topRow->addWidget(m_statusLabel);
    mainLayout->addLayout(topRow);

    // 患者信息
    m_patientName = new QLabel(this);
    m_patientName->setObjectName("patientName");
    m_patientName->setFixedHeight(24);
    mainLayout->addWidget(m_patientName);

    m_patientGender = new QLabel(this);
    m_patientGender->setObjectName("patientGender");
    m_patientGender->setFixedHeight(20);
    mainLayout->addWidget(m_patientGender);

    m_realtimeHint = new QLabel(QStringLiteral("暂无实时数据"), this);
    m_realtimeHint->setObjectName("monitorMetric");
    m_realtimeHint->setFixedHeight(24);
    mainLayout->addWidget(m_realtimeHint);

    // rPPG 指标面板
    auto *rppgFrame = new QFrame(this);
    rppgFrame->setObjectName("rppgPanel");
    rppgFrame->setFixedHeight(64);
    auto *rppgLayout = new QHBoxLayout(rppgFrame);
    rppgLayout->setContentsMargins(4, 4, 4, 4);
    rppgLayout->setSpacing(8);

    // HR
    auto *hrBox = new QVBoxLayout();
    auto *hrLabel = new QLabel(QStringLiteral("HR"), rppgFrame);
    hrLabel->setObjectName("rppgLabel");
    hrLabel->setAlignment(Qt::AlignCenter);
    m_hrValue = new QLabel(QStringLiteral("--"), rppgFrame);
    m_hrValue->setObjectName("rppgValueHr");
    m_hrValue->setAlignment(Qt::AlignCenter);
    hrBox->addWidget(hrLabel);
    hrBox->addWidget(m_hrValue);
    rppgLayout->addLayout(hrBox);

    auto *sqiBox = new QVBoxLayout();
    auto *sqiLabel = new QLabel(QStringLiteral("SQI"), rppgFrame);
    sqiLabel->setObjectName("rppgLabel");
    sqiLabel->setAlignment(Qt::AlignCenter);
    m_sqiValue = new QLabel(QStringLiteral("--"), rppgFrame);
    m_sqiValue->setObjectName("rppgValueHrv");
    m_sqiValue->setAlignment(Qt::AlignCenter);
    sqiBox->addWidget(sqiLabel);
    sqiBox->addWidget(m_sqiValue);
    rppgLayout->addLayout(sqiBox);

    mainLayout->addWidget(rppgFrame);
    mainLayout->addStretch();
}

void BedCard::setData(const Bed &bed) {
    m_locationLabel->setText(m_roomNo.isEmpty()
        ? QStringLiteral("床位监测")
        : QStringLiteral("病房 %1").arg(m_roomNo));
    m_bedNoLabel->setText(QStringLiteral("床位 %1").arg(bed.bedNo));
    m_statusLabel->setText(bedStatusDisplayText(bed.status));
    applyStatusStyle(bed.status);
    applySeverityStyle(bed);

    if (bed.currentPatient.has_value()) {
        m_patientName->setText(bed.currentPatient->name);
        m_patientGender->setText(bed.currentPatient->gender);
    } else {
        m_patientName->setText(QStringLiteral("暂无患者"));
        m_patientGender->setText(QStringLiteral("--"));
    }

    // rPPG 指标约定：负值表示后端尚未提供有效实时值。
    m_hrValue->setText(bed.hr >= 0
        ? QString::number(static_cast<int>(bed.hr))
        : QStringLiteral("--"));

    m_sqiValue->setText(bed.sqi >= 0
        ? QLocale().toString(bed.sqi, 'f', 2)
        : QStringLiteral("--"));

    setRealtimeHint(bed.hr < 0 && bed.sqi < 0
        ? QStringLiteral("暂无实时数据")
        : QStringLiteral("实时数据已同步"));
}

void BedCard::setRealtimeHint(const QString &hintText) {
    m_realtimeHint->setText(hintText);
}

void BedCard::applyStatusStyle(BedStatus status) {
    QString statusType;
    switch (status) {
        case BedStatus::Empty:       statusType = "empty"; break;
        case BedStatus::Occupied:
        case BedStatus::Online:      statusType = "occupied"; break;
        case BedStatus::Maintaining: statusType = "maintaining"; break;
        case BedStatus::Reserved:    statusType = "reserved"; break;
        default:                     statusType = "unknown"; break;
    }

    if (statusType == "empty") {
        m_statusLabel->setObjectName("bedStatusEmpty");
    } else if (statusType == "occupied") {
        m_statusLabel->setObjectName("bedStatusOccupied");
    } else if (statusType == "maintaining") {
        m_statusLabel->setObjectName("bedStatusMaintaining");
    } else if (statusType == "reserved") {
        m_statusLabel->setObjectName("bedStatusReserved");
    } else {
        m_statusLabel->setObjectName("bedStatusUnknown");
    }

    // QSS 对 objectName 有选择器依赖，更新后需强制刷新。
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
}

void BedCard::applySeverityStyle(const Bed &bed) {
    QString severity = QStringLiteral("normal");
    if (bed.status == BedStatus::Empty) {
        severity = QStringLiteral("empty");
    } else if (bed.hr >= 110.0) {
        // HR 阈值先走危急，便于一眼定位高风险床位。
        severity = QStringLiteral("critical");
    } else if (bed.sqi >= 0.0 && bed.sqi < 0.5) {
        severity = QStringLiteral("warning");
    }

    if (property("severity").toString() != severity) {
        setProperty("severity", severity);
        style()->unpolish(this);
        style()->polish(this);
    }
}

