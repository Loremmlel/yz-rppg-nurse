#include "WardService.h"
#include "ApiClient.h"

#include <QJsonDocument>
#include <QJsonObject>

namespace {
void applyMockVitals(QVector<Room> &rooms) {
    int occupiedIndex = 0;
    for (auto &room : rooms) {
        for (auto &bed : room.beds) {
            bed.hr = -1.0;
            bed.sqi = -1.0;
            bed.hrv = -1.0;

            if (bed.status != BedStatus::Occupied) {
                continue;
            }

            // 保留少量固定样例，便于验证危急/警告态。
            if (room.roomNo == QStringLiteral("101") && bed.bedNo == QStringLiteral("1")) {
                bed.hr = 120.0;
                bed.sqi = 0.91;
                bed.hrv = 0.91;
            } else if (room.roomNo == QStringLiteral("102") && bed.bedNo == QStringLiteral("2")) {
                bed.hr = 70.0;
                bed.sqi = 0.40;
                bed.hrv = 0.40;
            } else {
                bed.hr = 72.0 + (occupiedIndex % 6) * 3.0;
                bed.sqi = 0.72 + (occupiedIndex % 4) * 0.05;
                bed.hrv = 0.72 + (occupiedIndex % 4) * 0.05;
            }

            ++occupiedIndex;
        }
    }
}
} // namespace

WardService::WardService(QObject *parent)
    : QObject(parent)
    , m_apiClient(ApiClient::instance()) {
}

void WardService::fetchWardList() {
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
    m_apiClient->getJson(
        QStringLiteral("/api/wards/%1/rooms").arg(wardCode),
        [this, wardCode](const QJsonDocument &doc) {
        QVector<Room> rooms;
        for (const auto &val : doc.array()) {
            rooms.append(Room::fromJson(val.toObject()));
        }
        applyMockVitals(rooms);
        emit roomsReady(wardCode, rooms);
    },
        [this, wardCode](const QString &errorMessage) {
            emit networkError(QStringLiteral("获取病房数据失败 [%1]: %2")
                                  .arg(wardCode, errorMessage));
        });
}

