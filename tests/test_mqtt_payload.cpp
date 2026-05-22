#include <gtest/gtest.h>

#include "spi_ac/mqtt_data_map.hpp"
#include "spi_ac/mqtt_payload.hpp"

using namespace spi_ac;

TEST(MqttPayloadTest, BuildNotifyContainsBody) {
    AcRealData real{};
    real.freq = 50.0f;
    real.vol[0] = 220.0f;
    AcPowerRate totals{};
    const auto pts = build_mqtt_points(real, totals);
    const std::string json = mqtt_build_notify_json(pts, 1);

    EXPECT_NE(json.find("\"body\""), std::string::npos);
    EXPECT_NE(json.find("\"freq_hz\""), std::string::npos);
    EXPECT_NE(json.find("50.000"), std::string::npos);
}

TEST(MqttPayloadTest, ParseQueryAllData) {
    const std::string req =
        R"({"timestamp":"2020-01-01T00:00:00Z","data":{"allData":"1","devlist":[]}})";
    bool all = false;
    std::vector<std::string> names;
    EXPECT_TRUE(mqtt_parse_query_request(req, all, names));
    EXPECT_TRUE(all);
}

TEST(MqttPayloadTest, QueryResponseDevlist) {
    AcRealData real{};
    real.freq   = 50.0f;
    real.vol[0] = 230.5f;
    const auto map = mqtt_points_map(real, AcPowerRate{});

    const std::string req =
        R"({"data":{"allData":"0","devlist":["A_vol","freq_hz"]}})";
    const std::string rsp = mqtt_build_query_response_json(map, req, 2);

    EXPECT_NE(rsp.find("\"statusDesc\""), std::string::npos);
    EXPECT_NE(rsp.find("230.500"), std::string::npos);
    EXPECT_NE(rsp.find("50.000"), std::string::npos);
}

TEST(MqttPayloadTest, ParseDownRequestTopic) {
    MqttTopicParts parts;
    ASSERT_TRUE(mqtt_parse_request_topic("/data/down/request/acSample", parts));
    EXPECT_EQ(parts.operate, "get");
    EXPECT_EQ(parts.info_target, "acSample");
}

TEST(MqttPayloadTest, ParseShortRequestTopic) {
    MqttTopicParts parts;
    ASSERT_TRUE(mqtt_parse_request_topic("/request/acSample", parts));
    EXPECT_EQ(parts.operate, "get");
    EXPECT_EQ(parts.info_target, "acSample");
}
