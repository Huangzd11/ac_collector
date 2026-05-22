#pragma once

#include <cstdint>
#include <memory>

#include "spi_ac/error.hpp"
#include "spi_ac/transport.hpp"
#include "spi_ac/types.hpp"

namespace spi_ac {

struct SamplerConfig {
    int post_write_delay_us{300000};
    int retry_count{3};
    /** SPI 应答解析字节偏移（-1=自动探测） */
    int rx_offset{-1};
    /** 为 true 时在 stderr 打印 SPI 收发十六进制及 CRC 诊断 */
    bool debug_hex{false};
};

/** 交采采集器：读 DI=0x0102 实时数据 */
class AcSampler {
public:
    AcSampler(std::unique_ptr<ISpiTransport> transport, SamplerConfig cfg = {});

    AcError fetch_real(AcRealData& out);

    uint32_t failed_count() const { return failed_count_; }

private:
    std::unique_ptr<ISpiTransport> transport_;
    SamplerConfig cfg_;
    uint32_t failed_count_{0};
};

}  // namespace spi_ac
