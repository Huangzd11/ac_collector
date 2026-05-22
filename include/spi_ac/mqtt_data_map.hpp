#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "spi_ac/energy.hpp"
#include "spi_ac/types.hpp"

namespace spi_ac {

/** 与 ac_app ac_node 对应的单点：name + 字符串 value（浮点保留 3 位小数） */
struct MqttPoint {
    std::string name;
    std::string value;
};

/** 由实时数据与累计电能构建全量 MQTT 测点表 */
std::vector<MqttPoint> build_mqtt_points(const AcRealData& real, const AcPowerRate& totals);

/** 测点 name → value，便于按 devlist 查询 */
std::unordered_map<std::string, std::string> mqtt_points_map(const AcRealData& real,
                                                             const AcPowerRate& totals);

}  // namespace spi_ac
