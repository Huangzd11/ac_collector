#include <gtest/gtest.h>

#include "spi_ac/sampler.hpp"
#include "spi_ac/transport.hpp"
#include "test_helpers.hpp"

using namespace spi_ac;

TEST(SamplerTest, FetchRealViaMock) {
    auto resp = test::make_valid_real_response(50.1f);
    auto mock = std::make_unique<MockSpiTransport>();
    mock->set_read_payload(test::pack_real_rx(resp));
    mock->open();

    SamplerConfig cfg{};
    cfg.rx_offset = 1;
    AcSampler sampler(std::move(mock), cfg);

    AcRealData out{};
    EXPECT_EQ(sampler.fetch_real(out), AcError::Ok);
    EXPECT_FLOAT_EQ(out.freq, 50.1f);
    EXPECT_EQ(sampler.failed_count(), 0u);
}

TEST(SamplerTest, FetchFailsOnBadCrc) {
    auto resp = test::make_valid_real_response();
    resp.crc  = 0;
    auto mock = std::make_unique<MockSpiTransport>();
    mock->set_read_payload(test::pack_real_rx(resp));
    mock->open();

    AcSampler sampler(std::move(mock));
    AcRealData out{};
    EXPECT_NE(sampler.fetch_real(out), AcError::Ok);
    EXPECT_GE(sampler.failed_count(), 1u);
}
