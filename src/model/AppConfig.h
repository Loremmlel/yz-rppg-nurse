#pragma once
#include <QString>

/**
 * @brief 应用配置值对象
 *
 * 保存服务器连接等全局配置项，由 ConfigService 管理持久化。
 */
struct AppConfig {
    /** 默认回环地址，便于本地联调。 */
    static constexpr const char *kDefaultHost = "127.0.0.1";
    /** 默认服务端端口。 */
    static constexpr quint16    kDefaultPort  = 8080;

    QString serverHost = kDefaultHost;
    quint16 serverPort = kDefaultPort;

    AppConfig() = default;
    AppConfig(QString host, quint16 port)
        : serverHost(std::move(host)), serverPort(port) {}

    /**
     * @brief 返回 REST API 的基础 URL，如 "http://192.168.1.100:8080"
     */
    [[nodiscard]] QString baseUrl() const {
        return QStringLiteral("http://%1:%2").arg(serverHost).arg(serverPort);
    }
};

