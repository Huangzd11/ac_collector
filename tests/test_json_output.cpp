#include <gtest/gtest.h>

#include "spi_ac/json_output.hpp"
#include "test_helpers.hpp"

using namespace spi_ac;

TEST(JsonOutputTest, RealDataContainsMqttFields) {
    auto resp = test::make_valid_real_response(50.0f);
    const std::string json = real_data_to_json(resp.real);

    EXPECT_NE(json.find("\"0x0102\""), std::string::npos);
    EXPECT_NE(json.find("freq_hz"), std::string::npos);
    EXPECT_NE(json.find("A_vol"), std::string::npos);
    EXPECT_NE(json.find("A_pwat"), std::string::npos);
}

TEST(JsonOutputTest, TickJsonIncludesEnergy) {
    auto resp = test::make_valid_real_response(50.0f);
    AcPowerRate totals{};
    totals.power_rate1.p_pos[0] = 1.5f;

    const std::string json =
        tick_to_json(resp.real, totals, AcError::Ok, true);

    EXPECT_NE(json.find("host_time"), std::string::npos);
    EXPECT_NE(json.find("energy_totals"), std::string::npos);
    EXPECT_NE(json.find("A_wat_pos_rate1"), std::string::npos);
}

TEST(JsonOutputTest, CompactOmitsZeroHarmonicsAndPulses) {
    auto resp = test::make_valid_real_response(50.0f);
    AcPowerRate totals{};

    JsonOutputOptions compact{};
    compact.pretty    = false;
    compact.omit_zero = true;

    const std::string json =
        tick_to_json(resp.real, totals, AcError::Ok, false, compact);

    EXPECT_EQ(json.find('\n'), std::string::npos);
    EXPECT_EQ(json.find("pulses"), std::string::npos);
    EXPECT_EQ(json.find("harmonics"), std::string::npos);
    EXPECT_NE(json.find("freq_hz"), std::string::npos);
}

TEST(JsonOutputTest, CompactKeepsNonZeroEnergyFields) {
    auto resp = test::make_valid_real_response(50.0f);
    AcPowerRate totals{};
    totals.power_rate2.q_neg[2] = 0.0002f;

    JsonOutputOptions compact{};
    compact.pretty    = false;
    compact.omit_zero = true;

    const std::string json =
        tick_to_json(resp.real, totals, AcError::Ok, true, compact);

    EXPECT_NE(json.find("C_var_neg_rate2"), std::string::npos);
    EXPECT_EQ(json.find("rate1"), std::string::npos);
    EXPECT_EQ(json.find("rate3"), std::string::npos);
}
