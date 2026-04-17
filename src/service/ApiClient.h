#pragma once

#include <QObject>

#include <functional>

class QJsonDocument;
class QJsonObject;
class QNetworkAccessManager;
class QUrl;

/**
 * @brief HTTP REST 客户端（单例）
 *
 * 统一封装 QNetworkAccessManager，并对外暴露 JSON 请求回调接口。
 * Base URL 来自 ConfigService，当配置更新后自动同步。
 *
 * 示例：
 * @code
 * ApiClient::instance()->getJson("/api/wards/list",
 *     [](const QJsonDocument &doc) { qInfo() << doc; },
 *     [](const QString &err) { qWarning() << err; });
 * @endcode
 */
class ApiClient : public QObject {
    Q_OBJECT

public:
    /**
     * @brief 获取全局单例实例。
     */
    static ApiClient *instance();

    using SuccessCallback = std::function<void(const QJsonDocument &)>;
    using ErrorCallback = std::function<void(const QString &)>;

    /**
     * @brief 发送 GET 请求并按 JSON 解析响应体。
     */
    void getJson(const QString &path,
                 const SuccessCallback &onSuccess,
                 const ErrorCallback &onError = nullptr);

    /**
     * @brief 发送 JSON POST 请求并按 JSON 解析响应体。
     */
    void postJson(const QString &path,
                  const QJsonObject &body,
                  const SuccessCallback &onSuccess,
                  const ErrorCallback &onError = nullptr);

private slots:
    void onConfigChanged();

private:
    explicit ApiClient(QObject *parent = nullptr);

    [[nodiscard]] QUrl buildUrl(const QString &path) const;

    QNetworkAccessManager *m_nam = nullptr;
    QString m_baseUrl;
};

