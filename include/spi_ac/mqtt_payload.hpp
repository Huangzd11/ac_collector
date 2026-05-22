#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "spi_ac/mqtt_data_map.hpp"

namespace spi_ac {

/** ac_app 风格时间戳：YYYY-M-DTH:M:SZ */
std::string mqtt_timestamp_z();

/**
 * 主动上报报文（creat_notify_message）
 * body: [{name,value}, ...]
 */
std::string mqtt_build_notify_json(const std::vector<MqttPoint>& points, int token);

/**
 * 解析下发查询：data.allData / data.devlist
 * @return false 表示报文非法
 */
bool mqtt_parse_query_request(const std::string& payload, bool& all_data,
                              std::vector<std::string>& dev_names);

/**
 * 查询应答（prase_create_message）
 */
std::string mqtt_build_query_response_json(const std::unordered_map<std::string, std::string>& points,
                                           const std::string& request_payload, int token);

/**
 * 解析请求主题，支持两种格式：
 * - ac_app 五段：/{app}/{operate}/request/acSample/{object}
 * - 简版两段：/request/acSample（固定 operate=get）
 */
struct MqttTopicParts {
    std::string app;
    std::string operate;
    std::string info_type;
    std::string info_target;
    std::string info_object;
    /** 简版主题 /request/acSample */
    bool short_format{false};
};

bool mqtt_parse_request_topic(const std::string& topic, MqttTopicParts& out);

}  // namespace spi_ac
