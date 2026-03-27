#include "BedCard.h"

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStyle>

BedCard::BedCard(QWidget *parent) : QFrame(parent) {
    setObjectName("bedCard");
    setFixedSize(180, 210);
    initUI();
}

void BedCard::initUI() {
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(6);

    // —— 顶部行：床位号 + 状态标签 ——
    auto *topRow = new QHBoxLayout();
    m_bedNoLabel = new QLabel(this);
    m_bedNoLabel->setObjectName("bedNo");

    m_statusLabel = new QLabel(this);
    m_statusLabel->setObjectName("bedStatusUnknown");
    m_statusLabel->setAlignment(Qt::AlignCenter);

    topRow->addWidget(m_bedNoLabel);
    topRow->addStretch();
    topRow->addWidget(m_statusLabel);
    mainLayout->addLayout(topRow);

    // —— 患者信息 ——
    m_patientName = new QLabel(this);
    m_patientName->setObjectName("patientName");
    mainLayout->addWidget(m_patientName);

    m_patientGender = new QLabel(this);
    m_patientGender->setObjectName("patientGender");
    mainLayout->addWidget(m_patientGender);

    mainLayout->addStretch();

    // —— rPPG 指标占位面板 ——
    auto *rppgFrame = new QFrame(this);
    rppgFrame->setObjectName("rppgPanel");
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

    // RR
    auto *rrBox = new QVBoxLayout();
    auto *rrLabel = new QLabel(QStringLiteral("RR"), rppgFrame);
    rrLabel->setObjectName("rppgLabel");
    rrLabel->setAlignment(Qt::AlignCenter);
    m_rrValue = new QLabel(QStringLiteral("--"), rppgFrame);
    m_rrValue->setObjectName("rppgValueRr");
    m_rrValue->setAlignment(Qt::AlignCenter);
    rrBox->addWidget(rrLabel);
    rrBox->addWidget(m_rrValue);
    rppgLayout->addLayout(rrBox);

    // HRV
    auto *hrvBox = new QVBoxLayout();
    auto *hrvLabel = new QLabel(QStringLiteral("HRV"), rppgFrame);
    hrvLabel->setObjectName("rppgLabel");
    hrvLabel->setAlignment(Qt::AlignCenter);
    m_hrvValue = new QLabel(QStringLiteral("--"), rppgFrame);
    m_hrvValue->setObjectName("rppgValueHrv");
    m_hrvValue->setAlignment(Qt::AlignCenter);
    hrvBox->addWidget(hrvLabel);
    hrvBox->addWidget(m_hrvValue);
    rppgLayout->addLayout(hrvBox);

    mainLayout->addWidget(rppgFrame);
}

void BedCard::setData(const Bed &bed) {
    m_bedNoLabel->setText(QStringLiteral("床位 %1").arg(bed.bedNo));
    m_statusLabel->setText(bedStatusDisplayText(bed.status));
    applyStatusStyle(bed.status);

    if (bed.currentPatient.has_value()) {
        m_patientName->setText(bed.currentPatient->name);
        m_patientGender->setText(bed.currentPatient->gender);
        m_patientName->show();
        m_patientGender->show();
    } else {
        m_patientName->hide();
        m_patientGender->hide();
    }

    // rPPG 指标：-1 表示暂无数据
    m_hrValue->setText(bed.hr >= 0
        ? QString::number(static_cast<int>(bed.hr))
        : QStringLiteral("--"));
    m_rrValue->setText(bed.rr >= 0
        ? QString::number(static_cast<int>(bed.rr))
        : QStringLiteral("--"));
    m_hrvValue->setText(bed.hrv >= 0
        ? QString::number(static_cast<int>(bed.hrv))
        : QStringLiteral("--"));
}

void BedCard::applyStatusStyle(BedStatus status) {
    QString statusType;
    switch (status) {
        case BedStatus::Empty:       statusType = "empty"; break;
        case BedStatus::Occupied:    statusType = "occupied"; break;
        case BedStatus::Maintaining: statusType = "maintaining"; break;
        case BedStatus::Reserved:    statusType = "reserved"; break;
        default:                     statusType = "empty"; break;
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

    // 对象名变化后刷新样式
    m_statusLabel->style()->unpolish(m_statusLabel);
    m_statusLabel->style()->polish(m_statusLabel);
}

