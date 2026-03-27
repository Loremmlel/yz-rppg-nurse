#include "WardService.h"
#include "ApiClient.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QtGlobal>

namespace {
const bool kUseMockData = qEnvironmentVariableIsEmpty("NURSE_USE_REAL_API");

Bed makeBed(const QString &bedNo,
            BedStatus status,
            const QString &name,
            double hr,
            double sqi) {
    Bed bed;
    bed.bedNo = bedNo;
    bed.status = status;
    bed.hr = hr;
    bed.hrv = sqi;
    if (!name.isEmpty()) {
        Patient patient;
        patient.name = name;
        patient.gender = QStringLiteral("女");
        bed.currentPatient = patient;
    }
    return bed;
}

QVector<Room> mockRoomsForWard(const QString &wardCode) {
    Q_UNUSED(wardCode);

    Room room101;
    room101.roomNo = QStringLiteral("101");
    room101.beds = {
        makeBed(QStringLiteral("1"), BedStatus::Occupied, QStringLiteral("张伟"), 120.0, 0.91),
        makeBed(QStringLiteral("2"), BedStatus::Empty, QString(), -1.0, -1.0)
    };

    Room room102;
    room102.roomNo = QStringLiteral("102");
    room102.beds = {
        makeBed(QStringLiteral("1"), BedStatus::Occupied, QStringLiteral("王敏"), 82.0, 0.86),
        makeBed(QStringLiteral("2"), BedStatus::Occupied, QStringLiteral("李娜"), 70.0, 0.40),
        makeBed(QStringLiteral("3"), BedStatus::Occupied, QStringLiteral("赵鹏"), 76.0, 0.73)
    };

    Room room103;
    room103.roomNo = QStringLiteral("103");
    room103.beds = {
        makeBed(QStringLiteral("1"), BedStatus::Occupied, QStringLiteral("陈静"), 88.0, 0.79),
        makeBed(QStringLiteral("2"), BedStatus::Maintaining, QString(), -1.0, -1.0)
    };

    return {room101, room102, room103};
}
} // namespace

WardService::WardService(QObject *parent)
    : QObject(parent)
    , m_apiClient(ApiClient::instance()) {
}

void WardService::fetchWardList() {
    if (kUseMockData) {
        emit wardListReady({
            QStringLiteral("内科一区"),
            QStringLiteral("内科二区"),
            QStringLiteral("外科一区")
        });
        return;
    }

    m_apiClient->getJson(
        QStringLiteral("/api/wards/list"),
        [this](const QJsonDocument &doc) {
        QStringList codes;
        for (const auto &val : doc.array()) {
            // 每个元素是 WardBriefDto { wardCode }
            codes.append(val.toObject().value("wardCode").toString());
        }
        emit wardListReady(codes);
    },
        [this](const QString &errorMessage) {
            emit networkError(QStringLiteral("获取病区列表失败: %1").arg(errorMessage));
        });
}

void WardService::fetchRooms(const QString &wardCode) {
    if (kUseMockData) {
        emit roomsReady(wardCode, mockRoomsForWard(wardCode));
        return;
    }

    m_apiClient->getJson(
        QStringLiteral("/api/wards/%1/rooms").arg(wardCode),
        [this, wardCode](const QJsonDocument &doc) {
        QVector<Room> rooms;
        for (const auto &val : doc.array()) {
            rooms.append(Room::fromJson(val.toObject()));
        }
        emit roomsReady(wardCode, rooms);
    },
        [this, wardCode](const QString &errorMessage) {
            emit networkError(QStringLiteral("获取病房数据失败 [%1]: %2")
                                  .arg(wardCode, errorMessage));
        });
}

