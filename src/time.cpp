#include "spi_ac/time.hpp"

#include <ctime>
#include <sys/time.h>

namespace spi_ac {

namespace {

/** 2000-01-01 00:00:00 UTC 近似秒数（与 ac_app 一致） */
constexpr uint32_t kEpoch2000Sec = 10957u * 24u * 3600u;

}  // namespace

void fill_ac_time(AcTime3& out) {
    struct timeval tv {};
    gettimeofday(&tv, nullptr);

    const std::time_t now = tv.tv_sec;
    struct tm local_tm {};
    localtime_r(&now, &local_tm);

    out.year   = static_cast<uint8_t>(local_tm.tm_year + 1900 - 2000);
    out.month  = static_cast<uint8_t>(local_tm.tm_mon + 1);
    out.date   = static_cast<uint8_t>(local_tm.tm_mday);
    out.hour   = static_cast<uint8_t>(local_tm.tm_hour);
    out.minute = static_cast<uint8_t>(local_tm.tm_min);
    out.second = static_cast<uint8_t>(local_tm.tm_sec);
    out.week   = 0;
    out.state  = 0;
    out.sec    = static_cast<uint32_t>(now - kEpoch2000Sec);
    out.usec   = static_cast<uint32_t>(tv.tv_usec);
}

}  // namespace spi_ac
