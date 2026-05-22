#include "spi_ac/ac_config.hpp"

#include <cctype>
#include <fstream>
#include <sstream>

namespace spi_ac {

namespace {

/** 去掉字符串外的 // 行注释（不破坏 broker 中 tcp://） */
std::string strip_json_comments(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    bool in_string = false;
    for (std::size_t i = 0; i < raw.size(); ++i) {
        const char c = raw[i];
        if (c == '"') {
            in_string = !in_string;
            out += c;
            continue;
        }
        if (!in_string && c == '/' && i + 1 < raw.size() && raw[i + 1] == '/') {
            while (i < raw.size() && raw[i] != '\n') {
                ++i;
            }
            if (i < raw.size()) {
                out += '\n';
            }
            continue;
        }
        out += c;
    }
    return out;
}

std::string trim(const std::string& s) {
    std::size_t b = 0;
    while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b]))) {
        ++b;
    }
    std::size_t e = s.size();
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1]))) {
        --e;
    }
    return s.substr(b, e - b);
}

bool extract_json_string(const std::string& json, const char* key, std::string& out) {
    const std::string pat = std::string("\"") + key + "\"";
    const auto pos = json.find(pat);
    if (pos == std::string::npos) {
        return false;
    }
    const auto colon = json.find(':', pos + pat.size());
    if (colon == std::string::npos) {
        return false;
    }
    const auto q1 = json.find('"', colon + 1);
    if (q1 == std::string::npos) {
        return false;
    }
    const auto q2 = json.find('"', q1 + 1);
    if (q2 == std::string::npos) {
        return false;
    }
    out = json.substr(q1 + 1, q2 - q1 - 1);
    return true;
}

bool extract_json_bool(const std::string& json, const char* key, bool& out) {
    const std::string pat = std::string("\"") + key + "\"";
    const auto pos = json.find(pat);
    if (pos == std::string::npos) {
        return false;
    }
    const auto colon = json.find(':', pos);
    if (colon == std::string::npos) {
        return false;
    }
    const auto slice = trim(json.substr(colon + 1, 12));
    if (slice.find("true") == 0 || slice.find("1") == 0) {
        out = true;
        return true;
    }
    if (slice.find("false") == 0 || slice.find("0") == 0) {
        out = false;
        return true;
    }
    return false;
}

bool extract_json_int(const std::string& json, const char* key, int& out) {
    const std::string pat = std::string("\"") + key + "\"";
    const auto pos = json.find(pat);
    if (pos == std::string::npos) {
        return false;
    }
    const auto colon = json.find(':', pos);
    if (colon == std::string::npos) {
        return false;
    }
    out = std::atoi(json.c_str() + colon + 1);
    return true;
}

void apply_string_field(const std::string& json, const char* key, std::string& field) {
    std::string v;
    if (extract_json_string(json, key, v)) {
        field = std::move(v);
    }
}

void load_mqtt_fields(const std::string& content, MqttConfig& mqtt) {
    extract_json_bool(content, "enabled", mqtt.enabled);
    extract_json_bool(content, "periodic_report", mqtt.periodic_report);
    apply_string_field(content, "broker", mqtt.broker);
    apply_string_field(content, "client_id", mqtt.client_id);
    apply_string_field(content, "username", mqtt.username);
    apply_string_field(content, "password", mqtt.password);
    extract_json_int(content, "qos", mqtt.qos);
    apply_string_field(content, "publish_topic", mqtt.publish_topic);
    apply_string_field(content, "response_topic", mqtt.response_topic);
    apply_string_field(content, "subscribe_topic", mqtt.subscribe_topic);
    if (mqtt.qos < 0 || mqtt.qos > 2) {
        mqtt.qos = 1;
    }
}

}  // namespace

bool load_ac_config(const std::string& path, AcConfig& cfg) {
    std::ifstream f(path);
    if (!f) {
        return false;
    }

    const std::string raw((std::istreambuf_iterator<char>(f)),
                          std::istreambuf_iterator<char>());
    const std::string content = strip_json_comments(raw);

    AcConfig loaded = cfg;
    extract_json_int(content, "interval_sec", loaded.interval_sec);
    load_mqtt_fields(content, loaded.mqtt);

    if (loaded.interval_sec < 1) {
        loaded.interval_sec = 1;
    }

    cfg = std::move(loaded);
    return true;
}

bool save_ac_config_template(const std::string& path, const AcConfig& cfg) {
    const MqttConfig& m = cfg.mqtt;
    std::ostringstream os;
    os << "{\n"
       << "  \"interval_sec\": " << cfg.interval_sec << ",\n"
       << "  \"enabled\": " << (m.enabled ? "true" : "false") << ",\n"
       << "  \"periodic_report\": " << (m.periodic_report ? "true" : "false") << ",\n"
       << "  \"broker\": \"" << m.broker << "\",\n"
       << "  \"client_id\": \"" << m.client_id << "\",\n"
       << "  \"username\": \"" << m.username << "\",\n"
       << "  \"password\": \"" << m.password << "\",\n"
       << "  \"qos\": " << m.qos << ",\n"
       << "  \"publish_topic\": \"" << m.publish_topic << "\",\n"
       << "  \"response_topic\": \"" << m.response_topic << "\",\n"
       << "  \"subscribe_topic\": \"" << m.subscribe_topic << "\"\n"
       << "}\n";

    std::ofstream f(path, std::ios::trunc);
    if (!f) {
        return false;
    }
    f << os.str();
    return true;
}

}  // namespace spi_ac
