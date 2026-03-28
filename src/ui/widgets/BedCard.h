#pragma once
#include <QFrame>
#include <QLabel>

#include "../../model/Bed.h"

/**
 * @brief 床位卡片组件
 *
 * 以紧凑的卡片形式展示单个床位信息：
 *  - 床位号 / 状态
 *  - 患者姓名和性别（仅在住状态）
 *  - rPPG 指标占位 (HR / RR / HRV)
 */
class BedCard : public QFrame {
    Q_OBJECT

public:
    explicit BedCard(QWidget *parent = nullptr);

    void setRoomNo(const QString &roomNo);

    /**
     * @brief 用床位数据刷新卡片内容
     */
    void setData(const Bed &bed);

    void setRealtimeHint(const QString &hintText);

private:
    void initUI();

    /**
     * @brief 根据状态设置状态标签的动态属性，触发 QSS 样式变更
     */
    void applyStatusStyle(BedStatus status);
    void applySeverityStyle(const Bed &bed);

    QLabel *m_locationLabel = nullptr;
    QLabel *m_bedNoLabel    = nullptr;
    QLabel *m_statusLabel   = nullptr;
    QLabel *m_patientName   = nullptr;
    QLabel *m_patientGender = nullptr;
    QLabel *m_realtimeHint  = nullptr;

    // rPPG 指标
    QLabel *m_hrValue  = nullptr;
    QLabel *m_sqiValue = nullptr;

    QString m_roomNo;
};

