#pragma once

/**
 * @file types.hpp
 * @brief 交采协议类型定义（字段与 ac_app/task_ac.h 保持一致）
 */

#include <cstdint>

namespace spi_ac {

/** 时间戳（定义在 pack 外，与 ac_app/task_ac.h 一致） */
struct AcTime3 {
    uint8_t  year;   ///< 1 表示 2001 年
    uint8_t  month;
    uint8_t  date;
    uint8_t  hour;
    uint8_t  minute;
    uint8_t  second;
    uint8_t  week;
    uint8_t  state;
    uint32_t sec;    ///< 自 2000-01-01 00:00:00 起的秒数
    uint32_t usec;
};

#pragma pack(push, 2)

/** 协议常量 */
constexpr uint32_t kFrmHead = 0xFEFEFEFEu;
constexpr uint32_t kFrmEnd  = 0xFCFCFCFCu;
constexpr uint8_t  kAddrJc  = 0x01u;
constexpr uint8_t  kFcRead  = 0x03u;

/** 唯一支持的实时数据 DI */
constexpr uint16_t kDiReal = 0x0102u;

constexpr uint32_t kPulseConst = 6400u;

/** 四费率时段配置（小时区间，闭区间） */
struct AcRateConfig {
    uint8_t rate1[2]{0, 6};
    uint8_t rate2[2]{7, 12};
    uint8_t rate3[2]{13, 18};
    uint8_t rate4[2]{19, 23};
};

/** 电能（浮点，由脉冲换算） */
struct AcPower {
    static constexpr int kPhaseCount = 4;
    float p_pos[kPhaseCount]{};
    float p_neg[kPhaseCount]{};
    float q_pos[kPhaseCount]{};
    float q_neg[kPhaseCount]{};
    float q1[kPhaseCount]{};
    float q2[kPhaseCount]{};
    float q3[kPhaseCount]{};
    float q4[kPhaseCount]{};
};

struct AcPowerRate {
    static constexpr int kRateCount = 4;
    AcPower power_rate1{};
    AcPower power_rate2{};
    AcPower power_rate3{};
    AcPower power_rate4{};
};

/** 读实时数据请求帧 */
struct AcRealRequest {
    uint32_t head{kFrmHead};
    uint8_t  addr{kAddrJc};
    uint8_t  fc{kFcRead};
    uint16_t di{kDiReal};
    uint16_t datalen{sizeof(AcTime3)};
    AcTime3  tm{};
    uint16_t crc{};
    uint32_t end{kFrmEnd};
};

/** 交采实时数据（与 ac_real_t 一致） */
struct AcRealData {
    uint32_t head{};
    uint32_t sn{};
    uint32_t state{};

    float freq{};
    float vol[4]{};
    float cur[4]{};
    float pwr_p[4]{};
    float pwr_q[4]{};
    float pwr_s[4]{};
    float pwr_f[4]{};
    float angle_vol[3]{};
    float angle_cur[3]{};
    float thd_vol[3]{};
    float thd_cur[3]{};
    float volt_fund[3]{};
    float curr_fund[3]{};

    uint32_t p_pos[4]{};
    uint32_t p_neg[4]{};
    uint32_t q_pos[4]{};
    uint32_t q_neg[4]{};
    uint32_t q1[4]{};
    uint32_t q2[4]{};
    uint32_t q3[4]{};
    uint32_t q4[4]{};

    float har_vol[3][21]{};
    float har_cur[3][21]{};
    uint32_t end{};
};

/** 读实时数据应答帧（不含 SPI 首字节占位） */
struct AcRealResponse {
    uint8_t  addr{};
    uint8_t  fc{};
    uint16_t di{};
    uint16_t datalen{};
    AcRealData real{};
    uint16_t crc{};
};

#pragma pack(pop)

static_assert(sizeof(AcTime3) == 16, "AcTime3 size mismatch");
static_assert(sizeof(AcRealRequest) == 32, "AcRealRequest size mismatch");

}  // namespace spi_ac
