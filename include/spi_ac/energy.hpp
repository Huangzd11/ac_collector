#pragma once

#include <string>

#include "spi_ac/types.hpp"

namespace spi_ac {

/** 脉冲常数默认值 */
constexpr uint32_t kDefaultPulseConst = kPulseConst;

/**
 * @brief 电能累计：脉冲 → 浮点电能，按当前小时落入费率段并累加
 */
class AcEnergyStore {
public:
    explicit AcEnergyStore(std::string json_path = "./ac_power.json",
                           AcRateConfig rates = {},
                           uint32_t pulse_const = kDefaultPulseConst);

    /** 从实时数据中的脉冲字段更新当前费率段并累加 */
    void accumulate(const AcRealData& real);

    /** 将累计结果写入 JSON 文件（格式与 ac_app 兼容） */
    bool save() const;

    /** 从 JSON 文件加载；文件不存在时返回 false 但不报错 */
    bool load();

    const AcPowerRate& totals() const { return totals_; }
    const AcRateConfig& rates() const { return rates_; }

    /** 根据当前本地小时返回费率索引 0..3，无匹配返回 -1 */
    static int hour_to_rate_index(int hour, const AcRateConfig& rates);

private:
    std::string json_path_;
    AcRateConfig rates_;
    uint32_t pulse_const_;
    AcPowerRate totals_{};
};

/** 32 个 uint32_t 脉冲（p_pos..q4）转为 AcPower 浮点 */
AcPower pulses_to_power(const uint32_t* pulses, int count, uint32_t pulse_const);

}  // namespace spi_ac
