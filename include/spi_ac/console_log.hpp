#pragma once

/**
 * @file console_log.hpp
 * @brief 控制台与日志文件同步输出：[时间] [文件:行号] [级别] 消息
 */

#include <fstream>
#include <string>

namespace spi_ac {

enum class LogLevel { Info, Warn, Error };

/** 控制台 + log_dir/spi-ac[-suffix]-YYYY-MM-DD.log 同步写入 */
class ConsoleLog {
public:
    /**
     * @param log_dir 日志目录；为空则仅输出控制台
     * @param file_suffix 日志文件名后缀（空则用 spi-ac-日期.log）
     */
    explicit ConsoleLog(std::string log_dir = "log", std::string file_suffix = {});

    void log(LogLevel level, const char* file, int line, const std::string& msg,
             bool echo_console = true);
    void log_info(const char* file, int line, const std::string& msg, bool echo_console = true);
    void log_warn(const char* file, int line, const std::string& msg);
    void log_error(const char* file, int line, const std::string& msg);

    /** 生成一行日志文本（供测试校验格式） */
    std::string format_line(LogLevel level, const char* file, int line,
                            const std::string& msg) const;

    const std::string& log_dir() const { return log_dir_; }

private:
    void write_sync(LogLevel level, const std::string& line, bool echo_console);
    void append_file(const std::string& line);
    void ensure_file_open();
    std::string today_date() const;
    std::string timestamp_now() const;
    std::string log_file_path(const std::string& date) const;
    static const char* level_name(LogLevel level);
    static const char* basename_file(const char* path);
    static std::string trim_trailing_newline(std::string msg);

    std::string log_dir_;
    std::string file_suffix_;
    std::string current_date_;
    std::ofstream file_;
};

}  // namespace spi_ac
