#pragma once

/**
 * @file json_output.hpp
 * @brief 交采数据 JSON 序列化（字段名与 ac_app/task_mqtt.h 对齐）
 */

#include <cstdint>
#include <string>

#include "spi_ac/error.hpp"
#include "spi_ac/types.hpp"

namespace spi_ac {

/** CLI/日志 JSON 输出选项（不影响 MQTT 点表报文） */
struct JsonOutputOptions {
    /** false 时单行输出，无缩进换行 */
    bool pretty{true};
    /** true 时跳过近零浮点与 0 整型字段，并省略全零嵌套对象 */
    bool omit_zero{false};
};

class JsonWriter {
public:
    explicit JsonWriter(JsonOutputOptions opts = {});

    JsonWriter& object_begin(const char* key = nullptr);
    JsonWriter& object_end();
    JsonWriter& array_begin(const char* key = nullptr);
    JsonWriter& array_end();

    JsonWriter& key_raw(const char* key, const char* raw_value);
    JsonWriter& key_string(const char* key, const std::string& value);
    JsonWriter& key_hex(const char* key, uint32_t value);
    JsonWriter& key_uint(const char* key, uint64_t value);
    JsonWriter& key_int(const char* key, int64_t value);
    JsonWriter& key_float(const char* key, double value, int precision = 4);
    /** omit_zero 时近零则跳过，返回是否已写入 */
    bool key_float_if_significant(const char* key, double value, int precision = 4);
    bool key_uint_if_significant(const char* key, uint64_t value);
    JsonWriter& key_bool(const char* key, bool value);

    JsonWriter& value_uint(uint64_t value);
    JsonWriter& value_string(const char* value);

    std::string str() const { return out_; }

private:
    void comma();
    void newline_indent();

    std::string out_;
    JsonOutputOptions opts_;
    bool first_{true};
    int depth_{0};

    bool is_near_zero(double value) const;
};

void append_real_data_json(JsonWriter& w, const AcRealData& d, bool include_di = true,
                           JsonOutputOptions opts = {});

std::string real_data_to_json(const AcRealData& d);

void append_power_rate_json(JsonWriter& w, const AcPowerRate& totals,
                            JsonOutputOptions opts = {});

std::string power_rate_to_json(const AcPowerRate& totals);

/** 单次采集周期输出：实时 + 累计电能 */
std::string tick_to_json(const AcRealData& real, const AcPowerRate& totals, AcError real_err,
                         bool energy_saved, JsonOutputOptions opts = {});

}  // namespace spi_ac
