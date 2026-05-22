#include <gtest/gtest.h>

#include <fstream>

#include "spi_ac/ac_config.hpp"

using namespace spi_ac;

TEST(AcConfigTest, DefaultResponseTopic) {
    AcConfig cfg;
    EXPECT_EQ(cfg.mqtt.response_topic, "/data/up/response/acSample");
    EXPECT_EQ(cfg.interval_sec, 60);
}

TEST(AcConfigTest, LoadFromFile) {
    const std::string path = "/tmp/spi_ac_config_test.json";
    AcConfig tmpl{};
    tmpl.interval_sec           = 30;
    tmpl.mqtt.enabled           = true;
    tmpl.mqtt.broker            = "tcp://192.168.1.10:1883";
    tmpl.mqtt.client_id         = "gw01";
    tmpl.mqtt.publish_topic     = "/data/data/up";
    tmpl.mqtt.response_topic    = "/data/up/response/acSample";
    tmpl.mqtt.subscribe_topic   = "/+/+/request/acSample/#";
    tmpl.mqtt.periodic_report   = false;
    ASSERT_TRUE(save_ac_config_template(path, tmpl));

    AcConfig cfg;
    ASSERT_TRUE(load_ac_config(path, cfg));
    EXPECT_EQ(cfg.interval_sec, 30);
    EXPECT_TRUE(cfg.mqtt.enabled);
    EXPECT_FALSE(cfg.mqtt.periodic_report);
    EXPECT_EQ(cfg.mqtt.broker, "tcp://192.168.1.10:1883");
    EXPECT_EQ(cfg.mqtt.client_id, "gw01");
    EXPECT_EQ(cfg.mqtt.response_topic, "/data/up/response/acSample");
    std::remove(path.c_str());
}

TEST(AcConfigTest, MissingFileReturnsFalse) {
    AcConfig cfg;
    cfg.mqtt.enabled = true;
    EXPECT_FALSE(load_ac_config("/tmp/nonexistent_spi_ac_config.json", cfg));
}

TEST(AcConfigTest, LoadWithLineComments) {
    const std::string path = "/tmp/spi_ac_config_comment.json";
    std::ofstream f(path);
    f << "{\n"
         "  \"interval_sec\": 45,  // period\n"
         "  \"enabled\": true,  // enable mqtt\n"
         "  \"broker\": \"tcp://10.0.0.2:1883\"\n"
         "}\n";
    f.close();

    AcConfig cfg;
    ASSERT_TRUE(load_ac_config(path, cfg));
    EXPECT_EQ(cfg.interval_sec, 45);
    EXPECT_TRUE(cfg.mqtt.enabled);
    EXPECT_EQ(cfg.mqtt.broker, "tcp://10.0.0.2:1883");
    std::remove(path.c_str());
}

TEST(AcConfigTest, IntervalSecClampedToMinimum) {
    const std::string path = "/tmp/spi_ac_config_interval.json";
    std::ofstream f(path);
    f << "{\n  \"interval_sec\": 0\n}\n";
    f.close();

    AcConfig cfg;
    ASSERT_TRUE(load_ac_config(path, cfg));
    EXPECT_EQ(cfg.interval_sec, 1);
    std::remove(path.c_str());
}
