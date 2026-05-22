#include <gtest/gtest.h>

#include "spi_ac/protocol.hpp"
#include "test_helpers.hpp"

using namespace spi_ac;

/** 网关实测：datalen=820 时 CRC 累加 824 字节 */
TEST(ProtocolCrcTest, GatewayWireCrc824) {
    auto resp     = test::make_valid_real_response(50.0f);
    resp.datalen  = 820;
    resp.real.freq = 50.0f;
    const std::size_t crc_len = 6u + resp.datalen - 2u;
    resp.crc = sum_crc16(reinterpret_cast<const uint8_t*>(&resp), crc_len);

    auto rx = test::pack_real_rx(resp);
    AcRealData out{};
    EXPECT_EQ(parse_real_response(rx.data(), rx.size(), out, 0), AcError::Ok);
    EXPECT_FLOAT_EQ(out.freq, 50.0f);
}

TEST(ProtocolCrcTest, AutoOffsetAtByte1) {
    auto resp = test::make_valid_real_response(50.0f);
    auto rx   = test::pack_real_rx(resp);

    AcRealData out{};
    EXPECT_EQ(parse_real_response(rx.data(), rx.size(), out, 1), AcError::Ok);
    EXPECT_FLOAT_EQ(out.freq, 50.0f);
}
