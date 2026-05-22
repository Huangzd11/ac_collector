#include <gtest/gtest.h>

#include <fstream>
#include <regex>
#include <string>

#include "spi_ac/console_log.hpp"

using namespace spi_ac;

namespace {

std::string read_log_file(const std::string& dir) {
    const std::string path = dir + "/spi-ac-test.log";
    std::ifstream f(path);
    return std::string((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}

}  // namespace

TEST(ConsoleLogTest, FormatLineContainsTimeLevelFileLine) {
    ConsoleLog log("");
    const std::string line = log.format_line(LogLevel::Info, "apps/spi-ac-cli/main.cpp", 42,
                                             "spi-ac-cli 已启动");
    const std::regex pattern(
        R"(^\[\d{4}-\d{2}-\d{2} \d{2}:\d{2}:\d{2}\] \[main\.cpp:42\] \[INFO\] spi-ac-cli 已启动\n$)");
    EXPECT_TRUE(std::regex_match(line, pattern));
}

TEST(ConsoleLogTest, WriteInfoToDailyLogFile) {
    const std::string dir = "/tmp/spi_ac_console_log_test";
    ConsoleLog log(dir, "test");
    log.log_info(__FILE__, __LINE__, "hello");

    const std::string content = read_log_file(dir);
    EXPECT_NE(content.find("[INFO]"), std::string::npos);
    EXPECT_NE(content.find("[test_console_log.cpp:"), std::string::npos);
    EXPECT_NE(content.find("hello"), std::string::npos);
}
