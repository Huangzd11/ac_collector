#pragma once

#include <mutex>
#include <string>

//#include "spi_ac/energy.hpp"
#include "spi_ac/ac_config.hpp"
#include "spi_ac/types.hpp"

namespace spi_ac {

class ConsoleLog;

/**
 * @brief MQTT 服务：主动周期上报 + 订阅查询应答
 */
class AcMqttService {
public:
    explicit AcMqttService(MqttConfig cfg, ConsoleLog* log = nullptr);
    ~AcMqttService();

    AcMqttService(const AcMqttService&)            = delete;
    AcMqttService& operator=(const AcMqttService&) = delete;

    /** 连接 Broker 并订阅查询主题 */
    bool start();

    void stop();

    /** 更新最新采集快照（线程安全） */
    void update_snapshot(const AcRealData& real, const AcPowerRate& totals);

    /** 主动上报（notify）；成功返回 true */
    bool publish_notify();

    /** 维持连接并处理下发消息（主循环中调用） */
    void loop_yield(int timeout_ms = 100);

    bool is_connected() const { return connected_; }
    bool is_available() const;

    /** Paho 回调入口（内部使用） */
    void handle_incoming_message(const char* topic, const char* payload, int len);

    /** Paho 连接断开回调（内部使用） */
    void on_broker_disconnected(const char* cause);

private:
    void log_info(const char* file, int line, const std::string& msg) const;
    void log_warn(const char* file, int line, const std::string& msg) const;
    void log_error(const char* file, int line, const std::string& msg) const;

    MqttConfig cfg_;
    ConsoleLog* log_{nullptr};
    mutable std::mutex mtx_;
    AcRealData real_{};
    AcPowerRate totals_{};
    int token_{1};
    bool connected_{false};

    void* client_{nullptr};  // MQTTClient，避免无 Paho 时包含头文件
};

}  // namespace spi_ac
