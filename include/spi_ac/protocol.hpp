#pragma once

#include <cstdint>

#include "spi_ac/error.hpp"
#include "spi_ac/types.hpp"

namespace spi_ac {

/** 解析调试信息（联调 crc_mismatch 时用） */
struct ParseDebugInfo {
    int      rx_offset{1};
    uint16_t calc_crc{};
    uint16_t recv_crc{};
    uint16_t datalen{};
    bool     used_datalen_crc{false};
};

/** 组读实时数据请求帧（DI=0x0102，含 CRC） */
void build_read_request(AcRealRequest& req);

/**
 * 解析 SPI 读缓冲（DI=0x0102）
 * @param rx_offset 有效载荷偏移（默认 1，-1 自动探测）
 */
AcError parse_real_response(const uint8_t* rx, std::size_t rx_size, AcRealData& out,
                            int rx_offset = 1, ParseDebugInfo* dbg = nullptr);

int detect_real_response_offset(const uint8_t* rx, std::size_t rx_size);

std::size_t real_response_rx_size();

}  // namespace spi_ac
