#pragma once

#include <cstring>
#include <vector>

#include "spi_ac/crc.hpp"
#include "spi_ac/protocol.hpp"
#include "spi_ac/types.hpp"

namespace spi_ac::test {

inline std::vector<uint8_t> pack_real_rx(const AcRealResponse& resp) {
    std::vector<uint8_t> buf(spi_ac::real_response_rx_size(), 0);
    buf[0] = 0x00;
    std::memcpy(buf.data() + 1, &resp, sizeof(resp));
    return buf;
}

inline AcRealResponse make_valid_real_response(float freq = 50.0f) {
    AcRealResponse r{};
    r.addr      = kAddrJc;
    r.fc        = kFcRead;
    r.di        = kDiReal;
    r.datalen   = sizeof(AcRealData);
    r.real.freq = freq;
    r.crc       = sum_crc16(reinterpret_cast<const uint8_t*>(&r),
                      sizeof(AcRealResponse) - sizeof(r.crc));
    return r;
}

}  // namespace spi_ac::test
