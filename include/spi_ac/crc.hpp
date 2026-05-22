#pragma once

#include <cstddef>
#include <cstdint>

namespace spi_ac {

/** 累加和 CRC：按字节累加，取低 16 位（与 ac_app 一致） */
uint16_t sum_crc16(const uint8_t* data, std::size_t size);

}  // namespace spi_ac
