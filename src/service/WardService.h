#pragma once
#include <QObject>
#include <QStringList>
#include <QVector>

#include "../model/Room.h"

class ApiClient;

/**
 * @brief 病区/病房/床位数据服务
 *
 * 职责：
 *  - 通过 REST API 获取病区列表、指定病区的病房和床位数据
 *  - 异步请求，结果通过信号返回
 *
 * REST 契约：
 * - `GET /api/wards/list` -> wardCode 列表
 * - `GET /api/wards/{wardCode}/rooms` -> Room 列表
 */
class WardService : public QObject {
    Q_OBJECT

public:
    explicit WardService(QObject *parent = nullptr);

    /**
     * @brief 获取所有病区代码列表（轻量接口）
     *
     * 完成后发出 wardListReady 信号。
     */
    void fetchWardList();

    /**
     * @brief 获取指定病区下所有病房（含床位和患者）
     * @param wardCode 病区代码
     *
     * 完成后发出 roomsReady 信号。
     */
    void fetchRooms(const QString &wardCode);

signals:
    /**
     * @brief 病区列表获取完毕
     * @param wardCodes 病区代码列表
     */
    void wardListReady(const QStringList &wardCodes);

    /**
     * @brief 指定病区的病房数据获取完毕
     * @param wardCode 对应的病区代码
     * @param rooms 病房列表（含床位和患者）
     */
    void roomsReady(const QString &wardCode, const QVector<Room> &rooms);

    /**
     * @brief 网络请求失败
     * @param message 错误描述
     */
    void networkError(const QString &message);

private:
    ApiClient *m_apiClient = nullptr;
};

