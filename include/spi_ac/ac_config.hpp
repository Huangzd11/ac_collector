#pragma once

#include <string>

namespace spi_ac {

/** MQTT 连接与主题配置（默认与 ac_app/task_mqtt.cpp 对齐） */
struct MqttConfig {
    bool enabled{false};
    /** 周期采集成功后主动上报 */
    bool periodic_report{true};

    std::string broker{"tcp://127.0.0.1:1883"};
    std::string client_id{"spi_ac_cli"};
    std::string username{};
    std::string password{};
    int qos{1};

    /** 周期主动上报主题 */
    std::string publish_topic{"/data/up"};
    /** 查询应答发布主题 */
    std::string response_topic{"/data/up/response/acSample"};
    /** 下发查询订阅主题 */
    std::string subscribe_topic{"/data/down/request/acSample"};
};

/** spi-ac-cli 运行配置（采集周期 + MQTT） */
struct AcConfig {
    /** 周期采集间隔（秒） */
    int interval_sec{60};
    MqttConfig mqtt;
};

/**
 * 从 JSON 文件加载配置；文件不存在时返回 false，cfg 保持传入值
 */
bool load_ac_config(const std::string& path, AcConfig& cfg);

/** 写入默认配置模板（用于首次部署） */
bool save_ac_config_template(const std::string& path, const AcConfig& cfg = {});

}  // namespace spi_ac
