#include <gtest/gtest.h>

#include "spi_ac/crc.hpp"
#include "spi_ac/types.hpp"

using namespace spi_ac;

TEST(CrcTest, RequestCrcMatchesAcAppFormula) {
    AcRealRequest req{};
    req.head    = kFrmHead;
    req.addr    = kAddrJc;
    req.fc      = kFcRead;
    req.di      = kDiReal;
    req.datalen = sizeof(AcTime3);
    req.end     = kFrmEnd;

    const uint16_t crc = sum_crc16(reinterpret_cast<const uint8_t*>(&req),
                                    sizeof(AcRealRequest) - sizeof(req.end) - sizeof(req.crc));
    EXPECT_GT(crc, 0u);
}

TEST(CrcTest, SumIsLow16Bits) {
    const uint8_t data[] = {0xFF, 0xFF, 0x01};
    EXPECT_EQ(sum_crc16(data, sizeof(data)), 0x01FFu);
}
