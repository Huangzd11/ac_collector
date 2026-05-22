#include <filesystem>
#include <gtest/gtest.h>

#include "spi_ac/energy.hpp"

using namespace spi_ac;

TEST(EnergyTest, HourToRateIndex) {
    AcRateConfig rates{};
    EXPECT_EQ(AcEnergyStore::hour_to_rate_index(3, rates), 0);
    EXPECT_EQ(AcEnergyStore::hour_to_rate_index(10, rates), 1);
    EXPECT_EQ(AcEnergyStore::hour_to_rate_index(15, rates), 2);
    EXPECT_EQ(AcEnergyStore::hour_to_rate_index(20, rates), 3);
}

TEST(EnergyTest, PulseToPowerUsesConst) {
    const uint32_t pulses[4] = {6400, 3200, 0, 0};
    const AcPower p          = pulses_to_power(pulses, 4, 6400);
    EXPECT_FLOAT_EQ(p.p_pos[0], 1.0f);
    EXPECT_FLOAT_EQ(p.p_pos[1], 0.5f);
}

TEST(EnergyTest, SaveAndLoadRoundTrip) {
    const auto path = std::filesystem::temp_directory_path() / "spi_ac_power_test.json";
    std::filesystem::remove(path);

    AcRateConfig rates{};
    rates.rate1[0] = 0;
    rates.rate1[1] = 23;  // 全天归入费率 1，便于断言

    AcEnergyStore store(path.string(), rates);
    AcRealData real{};
    real.p_pos[0] = 6400;
    store.accumulate(real);
    ASSERT_TRUE(store.save());

    AcEnergyStore loaded(path.string(), rates);
    ASSERT_TRUE(loaded.load());
    EXPECT_GT(loaded.totals().power_rate1.p_pos[0], 0.0f);

    std::filesystem::remove(path);
}
