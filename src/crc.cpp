#include "spi_ac/crc.hpp"

#include <cstring>

namespace spi_ac {

uint16_t sum_crc16(const uint8_t* data, std::size_t size) {
    uint32_t sum = 0;
    for (std::size_t i = 0; i < size; ++i) {
        sum += data[i];
    }
    return static_cast<uint16_t>(sum & 0xFFFFu);
}

}  // namespace spi_ac
