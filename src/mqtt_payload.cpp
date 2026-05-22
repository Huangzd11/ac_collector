#include "spi_ac/mqtt_payload.hpp"

#include <chrono>
#include <cctype>
#include <ctime>
#include <iomanip>
#include <sstream>

#include "spi_ac/json_output.hpp"

namespace spi_ac {

namespace {

void append_point_object(JsonWriter& w, const MqttPoint& pt) {
    w.object_begin();
    w.key_string("name", pt.name);
    w.key_string("value", pt.value);
    w.object_end();
}

bool extract_json_string_value(const std::string& json, const char* key, std::string& out) {
    const std::string pat = std::string("\"") + key + "\"";
    const auto pos = json.find(pat);
    if (pos == std::string::npos) {
        return false;
    }
    auto q1 = json.find('"', pos + pat.size());
    if (q1 == std::string::npos) {
        return false;
    }
    q1 = json.find('"', q1 + 1);
    if (q1 == std::string::npos) {
        return false;
    }
    auto q2 = json.find('"', q1 + 1);
    if (q2 == std::string::npos) {
        return false;
    }
    out = json.substr(q1 + 1, q2 - q1 - 1);
    return true;
}

bool is_all_data_true(const std::string& v) {
    return v == "1" || v == "true";
}

void extract_devlist_names(const std::string& json, std::vector<std::string>& names) {
    const auto key_pos = json.find("\"devlist\"");
    if (key_pos == std::string::npos) {
        return;
    }
    auto arr = json.find('[', key_pos);
    if (arr == std::string::npos) {
        return;
    }
    auto end = json.find(']', arr);
    if (end == std::string::npos) {
        return;
    }
    std::size_t i = arr + 1;
    while (i < end) {
        auto q1 = json.find('"', i);
        if (q1 == std::string::npos || q1 >= end) {
            break;
        }
        auto q2 = json.find('"', q1 + 1);
        if (q2 == std::string::npos || q2 > end) {
            break;
        }
        names.push_back(json.substr(q1 + 1, q2 - q1 - 1));
        i = q2 + 1;
    }
}

int extract_token_from_request(const std::string& payload) {
    const auto pos = payload.find("\"token\"");
    if (pos == std::string::npos) {
        return 1;
    }
    auto colon = payload.find(':', pos);
    if (colon == std::string::npos) {
        return 1;
    }
    return std::atoi(payload.c_str() + colon + 1);
}

}  // namespace

std::string mqtt_timestamp_z() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    struct tm local_tm {};
    localtime_r(&t, &local_tm);
    std::ostringstream os;
    os << std::put_time(&local_tm, "%Y-%m-%dT%H:%M:%SZ");
    return os.str();
}

std::string mqtt_build_notify_json(const std::vector<MqttPoint>& points, int token) {
    JsonWriter w;
    w.object_begin();
    w.key_int("token", token);
    w.key_string("timestamp", mqtt_timestamp_z());
    w.key_string("data_row", "sigle");
    w.array_begin("body");
    for (const auto& pt : points) {
        append_point_object(w, pt);
    }
    w.array_end();
    w.object_end();
    return w.str();
}

bool mqtt_parse_query_request(const std::string& payload, bool& all_data,
                              std::vector<std::string>& dev_names) {
    all_data = false;
    dev_names.clear();

    const auto ad_pos = payload.find("allData");
    if (ad_pos != std::string::npos) {
        const auto slice = payload.substr(ad_pos, 24);
        if (slice.find("\"1\"") != std::string::npos || slice.find(":1") != std::string::npos ||
            slice.find("true") != std::string::npos) {
            all_data = true;
        }
    }

    std::string all_data_str;
    if (!all_data && extract_json_string_value(payload, "allData", all_data_str)) {
        all_data = is_all_data_true(all_data_str);
    }

    extract_devlist_names(payload, dev_names);
    return all_data || !dev_names.empty();
}

std::string mqtt_build_query_response_json(
    const std::unordered_map<std::string, std::string>& points,
    const std::string& request_payload, int token) {
    bool all_data = false;
    std::vector<std::string> dev_names;
    if (!mqtt_parse_query_request(request_payload, all_data, dev_names)) {
        JsonWriter w;
        w.object_begin();
        w.key_int("token", token);
        w.key_string("timestamp", mqtt_timestamp_z());
        w.key_int("statusCode", 0);
        w.key_string("statusDesc", "error");
        w.object_end();
        return w.str();
    }

    std::vector<MqttPoint> selected;
    if (all_data) {
        selected.reserve(points.size());
        for (const auto& kv : points) {
            selected.push_back({kv.first, kv.second});
        }
    } else {
        for (const auto& name : dev_names) {
            const auto it = points.find(name);
            if (it != points.end()) {
                selected.push_back({name, it->second});
            }
        }
    }

    JsonWriter w;
    w.object_begin();
    w.key_int("token", extract_token_from_request(request_payload));
    w.key_string("timestamp", mqtt_timestamp_z());
    w.key_int("statusCode", 0);
    w.key_string("statusDesc", "OK");
    w.object_begin("data");
    w.array_begin("devlist");
    for (const auto& pt : selected) {
        append_point_object(w, pt);
    }
    w.array_end();
    w.object_end();
    w.object_end();
    return w.str();
}

bool mqtt_parse_request_topic(const std::string& topic, MqttTopicParts& out) {
    out = {};
    if (topic.empty() || topic[0] != '/') {
        return false;
    }
    std::istringstream ss(topic);
    std::string seg;
    std::vector<std::string> parts;
    while (std::getline(ss, seg, '/')) {
        if (!seg.empty()) {
            parts.push_back(seg);
        }
    }

    // 简版：/request/acSample（与 conf 中 subscribe_topic 一致）
    if (parts.size() == 2 && parts[0] == "request") {
        out.short_format  = true;
        out.operate       = "get";
        out.info_type     = "request";
        out.info_target   = parts[1];
        out.app           = "spi_ac";
        out.info_object   = "data";
        return true;
    }

    // 三段：/get/request/acSample
    if (parts.size() == 3 && parts[1] == "request") {
        out.short_format  = true;
        out.operate       = parts[0];
        out.info_type     = "request";
        out.info_target   = parts[2];
        out.app           = "spi_ac";
        out.info_object   = "data";
        return true;
    }

    // 四段：/data/down/request/acSample（conf 默认 subscribe_topic）
    if (parts.size() == 4 && parts[2] == "request") {
        out.short_format  = true;
        out.operate       = "get";
        out.info_type     = "request";
        out.info_target   = parts[3];
        out.app           = parts[0];
        out.info_object   = "data";
        return true;
    }

    // ac_app 五段：/myapp/get/request/acSample/acReport
    if (parts.size() >= 5) {
        out.app         = parts[0];
        out.operate     = parts[1];
        out.info_type   = parts[2];
        out.info_target = parts[3];
        out.info_object = parts[4];
        return true;
    }

    return false;
}

}  // namespace spi_ac
