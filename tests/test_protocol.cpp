#include <gtest/gtest.h>

#include "spi_ac/protocol.hpp"
#include "test_helpers.hpp"

using namespace spi_ac;

TEST(ProtocolTest, StructSizes) {
    EXPECT_EQ(sizeof(AcRealRequest), 32u);
    EXPECT_EQ(sizeof(AcTime3), 16u);
    EXPECT_EQ(kDiReal, 0x0102u);
}

TEST(ProtocolTest, ParseValidRealResponse) {
    auto resp = test::make_valid_real_response(49.98f);
    auto rx   = test::pack_real_rx(resp);

    AcRealData out{};
    EXPECT_EQ(parse_real_response(rx.data(), rx.size(), out), AcError::Ok);
    EXPECT_FLOAT_EQ(out.freq, 49.98f);
}

TEST(ProtocolTest, RejectCrcMismatch) {
    auto resp = test::make_valid_real_response();
    resp.crc  = 0;
    auto rx   = test::pack_real_rx(resp);

    AcRealData out{};
    EXPECT_EQ(parse_real_response(rx.data(), rx.size(), out), AcError::CrcMismatch);
}

TEST(ProtocolTest, RejectWrongDi) {
    auto resp = test::make_valid_real_response();
    resp.di   = 0x0100;
    resp.crc  = sum_crc16(reinterpret_cast<const uint8_t*>(&resp),
                         sizeof(AcRealResponse) - sizeof(resp.crc));
    auto rx = test::pack_real_rx(resp);

    AcRealData out{};
    EXPECT_EQ(parse_real_response(rx.data(), rx.size(), out), AcError::FrameMismatch);
}
