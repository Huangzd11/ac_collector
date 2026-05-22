#include "spi_ac/console_log.hpp"

#include <chrono>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <sys/stat.h>

namespace spi_ac {

namespace {

bool mkdir_one(const std::string& path) {
    if (path.empty()) {
        return false;
    }
    struct stat st {};
    if (stat(path.c_str(), &st) == 0) {
        return S_ISDIR(st.st_mode);
    }
    return mkdir(path.c_str(), 0755) == 0 || errno == EEXIST;
}

}  // namespace

ConsoleLog::ConsoleLog(std::string log_dir, std::string file_suffix)
    : log_dir_(std::move(log_dir)), file_suffix_(std::move(file_suffix)) {
    if (!log_dir_.empty()) {
        mkdir_one(log_dir_);
    }
}

const char* ConsoleLog::level_name(LogLevel level) {
    switch (level) {
        case LogLevel::Info:
            return "INFO";
        case LogLevel::Warn:
            return "WARN";
        case LogLevel::Error:
            return "ERROR";
    }
    return "INFO";
}

const char* ConsoleLog::basename_file(const char* path) {
    if (path == nullptr) {
        return "";
    }
    const char* slash = std::strrchr(path, '/');
    if (slash == nullptr) {
        slash = std::strrchr(path, '\\');
    }
    return slash != nullptr ? slash + 1 : path;
}

std::string ConsoleLog::trim_trailing_newline(std::string msg) {
    while (!msg.empty() && (msg.back() == '\n' || msg.back() == '\r')) {
        msg.pop_back();
    }
    return msg;
}

std::string ConsoleLog::today_date() const {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    struct tm local_tm {};
    localtime_r(&t, &local_tm);
    std::ostringstream os;
    os << std::put_time(&local_tm, "%Y-%m-%d");
    return os.str();
}

std::string ConsoleLog::timestamp_now() const {
    const auto now = std::chrono::system_clock::now();
    const std::time_t t = std::chrono::system_clock::to_time_t(now);
    struct tm local_tm {};
    localtime_r(&t, &local_tm);
    std::ostringstream os;
    os << std::put_time(&local_tm, "%Y-%m-%d %H:%M:%S");
    return os.str();
}

std::string ConsoleLog::log_file_path(const std::string& date) const {
    if (file_suffix_.empty()) {
        return log_dir_ + "/spi-ac-" + date + ".log";
    }
    return log_dir_ + "/spi-ac-" + file_suffix_ + ".log";
}

void ConsoleLog::ensure_file_open() {
    if (log_dir_.empty()) {
        return;
    }
    const std::string today = today_date();
    if (file_.is_open() && (file_suffix_.empty() ? today == current_date_ : true)) {
        return;
    }
    if (file_.is_open()) {
        file_.close();
    }
    current_date_ = today;
    file_.open(log_file_path(today), std::ios::app);
}

void ConsoleLog::append_file(const std::string& line) {
    if (log_dir_.empty()) {
        return;
    }
    ensure_file_open();
    if (!file_.is_open()) {
        return;
    }
    file_ << line;
    file_.flush();
}

std::string ConsoleLog::format_line(LogLevel level, const char* file, int line,
                                    const std::string& msg) const {
    std::ostringstream os;
    os << '[' << timestamp_now() << "] [" << basename_file(file) << ':' << line << "] ["
       << level_name(level) << "] " << trim_trailing_newline(msg) << '\n';
    return os.str();
}

void ConsoleLog::write_sync(LogLevel level, const std::string& line, bool echo_console) {
    if (echo_console) {
        std::ostream& out =
            (level == LogLevel::Info) ? static_cast<std::ostream&>(std::cout)
                                      : static_cast<std::ostream&>(std::cerr);
        out << line;
        out.flush();
    }
    append_file(line);
}

void ConsoleLog::log(LogLevel level, const char* file, int line, const std::string& msg,
                     bool echo_console) {
    write_sync(level, format_line(level, file, line, msg), echo_console);
}

void ConsoleLog::log_info(const char* file, int line, const std::string& msg, bool echo_console) {
    log(LogLevel::Info, file, line, msg, echo_console);
}

void ConsoleLog::log_warn(const char* file, int line, const std::string& msg) {
    log(LogLevel::Warn, file, line, msg);
}

void ConsoleLog::log_error(const char* file, int line, const std::string& msg) {
    log(LogLevel::Error, file, line, msg);
}

}  // namespace spi_ac
