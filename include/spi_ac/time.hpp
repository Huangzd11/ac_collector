#pragma once

#include "spi_ac/types.hpp"

namespace spi_ac {

/** 用当前系统时间填充 AcTime3 */
void fill_ac_time(AcTime3& out);

}  // namespace spi_ac
