#include "spi_ac/mqtt_service.hpp"

#include "spi_ac/console_log.hpp"
#include "spi_ac/mqtt_data_map.hpp"
#include "spi_ac/mqtt_payload.hpp"

#include <cstring>
#include <sstream>

#if defined(SPI_AC_HAVE_PAHO_MQTT)
#include "MQTTClient.h"
#endif

namespace spi_ac {

#if defined(SPI_AC_HAVE_PAHO_MQTT)

namespace {

struct MqttCallbackCtx {
    AcMqttService* service{nullptr};
};

void on_connection_lost(void* context, char* cause) {
    auto* ctx = static_cast<MqttCallbackCtx*>(context);
    if (!ctx || !ctx->service) {
        return;
    }
    ctx->service->on_broker_disconnected(cause);
}

int on_message_arrived(void* context, char* topic_name, int /*topic_len*/,
                       MQTTClient_message* message) {
    auto* ctx = static_cast<MqttCallbackCtx*>(context);
    if (!ctx || !ctx->service || !message) {
        return 1;
    }
    const char* payload =
        message->payload ? static_cast<const char*>(message->payload) : "";
    ctx->service->handle_incoming_message(topic_name, payload,
                                            static_cast<int>(message->payloadlen));
    MQTTClient_freeMessage(&message);
    MQTTClient_free(topic_name);
    return 1;
}

void on_delivery_complete(void* /*context*/, MQTTClient_deliveryToken /*dt*/) {}

}  // namespace

#endif

AcMqttService::AcMqttService(MqttConfig cfg, ConsoleLog* log)
    : cfg_(std::move(cfg)), log_(log) {}

AcMqttService::~AcMqttService() { stop(); }

void AcMqttService::log_info(const char* file, int line, const std::string& msg) const {
    if (log_) {
        log_->log_info(file, line, msg);
    }
}

void AcMqttService::log_warn(const char* file, int line, const std::string& msg) const {
    if (log_) {
        log_->log_warn(file, line, msg);
    }
}

void AcMqttService::log_error(const char* file, int line, const std::string& msg) const {
    if (log_) {
        log_->log_error(file, line, msg);
    }
}

bool AcMqttService::is_available() const {
#if defined(SPI_AC_HAVE_PAHO_MQTT)
    return true;
#else
    return false;
#endif
}

bool AcMqttService::start() {
#if !defined(SPI_AC_HAVE_PAHO_MQTT)
    log_error(__FILE__, __LINE__, "未编译 MQTT 支持（缺少 libpaho-mqtt3c）");
    return false;
#else
    if (!cfg_.enabled) {
        return false;
    }
    if (client_) {
        return connected_;
    }

    MQTTClient cli = nullptr;
    const int rc_create =
        MQTTClient_create(&cli, cfg_.broker.c_str(), cfg_.client_id.c_str(),
                          MQTTCLIENT_PERSISTENCE_NONE, nullptr);
    if (rc_create != MQTTCLIENT_SUCCESS || !cli) {
        log_error(__FILE__, __LINE__, "MQTTClient_create 失败: " + std::to_string(rc_create));
        return false;
    }

    static MqttCallbackCtx cb_ctx;
    cb_ctx.service = this;
    MQTTClient_setCallbacks(cli, &cb_ctx, on_connection_lost, on_message_arrived,
                            on_delivery_complete);

    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    conn_opts.cleansession = 1;
    if (!cfg_.username.empty()) {
        conn_opts.username = cfg_.username.c_str();
        conn_opts.password = cfg_.password.c_str();
    }

    const int rc_conn = MQTTClient_connect(cli, &conn_opts);
    if (rc_conn != MQTTCLIENT_SUCCESS) {
        log_error(__FILE__, __LINE__,
                  "MQTT 连接失败: " + std::to_string(rc_conn) + " broker=" + cfg_.broker);
        MQTTClient_destroy(&cli);
        return false;
    }

    const int rc_sub =
        MQTTClient_subscribe(cli, cfg_.subscribe_topic.c_str(), cfg_.qos);
    if (rc_sub != MQTTCLIENT_SUCCESS) {
        log_error(__FILE__, __LINE__, "MQTT 订阅失败: " + std::to_string(rc_sub) +
                                          " topic=" + cfg_.subscribe_topic);
        MQTTClient_disconnect(cli, 10000);
        MQTTClient_destroy(&cli);
        return false;
    }

    client_     = cli;
    connected_  = true;
    std::ostringstream os;
    os << "MQTT 已连接 broker=" << cfg_.broker << " publish=" << cfg_.publish_topic
       << " response=" << cfg_.response_topic << " subscribe=" << cfg_.subscribe_topic;
    log_info(__FILE__, __LINE__, os.str());
    return true;
#endif
}

void AcMqttService::stop() {
#if defined(SPI_AC_HAVE_PAHO_MQTT)
    if (!client_) {
        connected_ = false;
        return;
    }
    auto* cli = static_cast<MQTTClient>(client_);
    MQTTClient_disconnect(cli, 5000);
    MQTTClient_destroy(&cli);
    client_    = nullptr;
    connected_ = false;
#endif
}

void AcMqttService::update_snapshot(const AcRealData& real, const AcPowerRate& totals) {
    std::lock_guard<std::mutex> lock(mtx_);
    real_    = real;
    totals_  = totals;
}

bool AcMqttService::publish_notify() {
#if !defined(SPI_AC_HAVE_PAHO_MQTT)
    return false;
#else
    if (!connected_ || !client_) {
        log_warn(__FILE__, __LINE__, "MQTT 周期上报数据失败：未连接 Broker");
        return false;
    }

    std::vector<MqttPoint> points;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        points = build_mqtt_points(real_, totals_);
    }

    const std::string json = mqtt_build_notify_json(points, token_++);
    MQTTClient_message msg = MQTTClient_message_initializer;
    msg.payload     = const_cast<char*>(json.c_str());
    msg.payloadlen  = static_cast<int>(json.size());
    msg.qos         = cfg_.qos;
    msg.retained    = 0;

    MQTTClient_deliveryToken dt = 0;
    auto* cli                     = static_cast<MQTTClient>(client_);
    const int rc = MQTTClient_publishMessage(cli, cfg_.publish_topic.c_str(), &msg, &dt);
    if (rc != MQTTCLIENT_SUCCESS) {
        log_warn(__FILE__, __LINE__,
                 "MQTT 周期上报数据失败 topic=" + cfg_.publish_topic + " rc=" +
                     std::to_string(rc));
        return false;
    }
    const int rc_wait = MQTTClient_waitForCompletion(cli, dt, 5000);
    if (rc_wait != MQTTCLIENT_SUCCESS) {
        log_warn(__FILE__, __LINE__,
                 "MQTT 周期上报数据失败 topic=" + cfg_.publish_topic + " wait_rc=" +
                     std::to_string(rc_wait));
        return false;
    }
    log_info(__FILE__, __LINE__,
             "MQTT 周期上报数据成功 topic=" + cfg_.publish_topic);
    return true;
#endif
}

void AcMqttService::on_broker_disconnected(const char* cause) {
    connected_ = false;
    std::ostringstream os;
    os << "MQTT 连接断开";
    if (cause) {
        os << ": " << cause;
    }
    log_warn(__FILE__, __LINE__, os.str());
}

void AcMqttService::loop_yield(int timeout_ms) {
#if defined(SPI_AC_HAVE_PAHO_MQTT)
    if (connected_ && client_) {
        (void)timeout_ms;
        MQTTClient_yield();
    }
#else
    (void)timeout_ms;
#endif
}

void AcMqttService::handle_incoming_message(const char* topic, const char* payload, int len) {
#if !defined(SPI_AC_HAVE_PAHO_MQTT)
    (void)topic;
    (void)payload;
    (void)len;
#else
    const std::string topic_str(topic);
    log_info(__FILE__, __LINE__, "订阅到：topic=" + topic_str);

    MqttTopicParts parts;
    if (!mqtt_parse_request_topic(topic, parts)) {
        log_warn(__FILE__, __LINE__, "查询应答失败：主题格式不符 topic=" + topic_str);
        return;
    }
    if (parts.operate != "get") {
        log_warn(__FILE__, __LINE__,
                 "查询应答失败：operate=" + parts.operate + "（仅处理 get）");
        return;
    }

    std::unordered_map<std::string, std::string> point_map;
    {
        std::lock_guard<std::mutex> lock(mtx_);
        point_map = mqtt_points_map(real_, totals_);
    }

    std::string req(payload, len > 0 ? static_cast<std::size_t>(len) : 0);
    const std::string rsp =
        mqtt_build_query_response_json(point_map, req, token_++);

    const std::string& rsp_topic = cfg_.response_topic;

    MQTTClient_message msg = MQTTClient_message_initializer;
    msg.payload    = const_cast<char*>(rsp.c_str());
    msg.payloadlen = static_cast<int>(rsp.size());
    msg.qos        = cfg_.qos;

    MQTTClient_deliveryToken dt = 0;
    auto* cli                     = static_cast<MQTTClient>(client_);
    const int rc = MQTTClient_publishMessage(cli, rsp_topic.c_str(), &msg, &dt);
    if (rc != MQTTCLIENT_SUCCESS) {
        log_warn(__FILE__, __LINE__,
                 "查询应答失败 topic=" + rsp_topic + " rc=" + std::to_string(rc));
        return;
    }
    // 在 on_message_arrived 回调内不可调用 waitForCompletion，会阻塞网络线程约 5s 后误报 -1，
    // 但 publishMessage 已成功时 Broker 侧通常已收到应答（可用 mosquitto_sub 验证）。
    //log_info(__FILE__, __LINE__, rsp);
    log_info(__FILE__, __LINE__, "查询应答成功 topic=" + rsp_topic);
#endif
}

}  // namespace spi_ac
