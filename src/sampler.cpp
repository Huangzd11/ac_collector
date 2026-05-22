#include "spi_ac/sampler.hpp"

#include <cstdio>
#include <vector>

#include <unistd.h>

#include "spi_ac/error.hpp"
#include "spi_ac/protocol.hpp"

namespace spi_ac {

namespace {

void dump_hex(const char* label, const uint8_t* buf, std::size_t len) {
    std::fprintf(stderr, "[spi-ac] %s (%zu): ", label, len);
    for (std::size_t i = 0; i < len; ++i) {
        std::fprintf(stderr, "%02X ", buf[i]);
    }
    std::fprintf(stderr, "\n");
}

}  // namespace

AcSampler::AcSampler(std::unique_ptr<ISpiTransport> transport, SamplerConfig cfg)
    : transport_(std::move(transport)), cfg_(cfg) {}

AcError AcSampler::fetch_real(AcRealData& out) {
    if (!transport_ || !transport_->is_open()) {
        ++failed_count_;
        return AcError::DeviceOpenFailed;
    }

    AcRealRequest req{};
    build_read_request(req);
    if (cfg_.debug_hex) {
        dump_hex("TX", reinterpret_cast<const uint8_t*>(&req), sizeof(req));
    }

    int ret = -1;
    for (int i = 0; i < cfg_.retry_count; ++i) {
        ret = transport_->write(reinterpret_cast<const uint8_t*>(&req), sizeof(req));
        if (ret > 0) {
            break;
        }
    }
    if (ret <= 0) {
        ++failed_count_;
        return AcError::SpiTransferFailed;
    }

    usleep(static_cast<useconds_t>(cfg_.post_write_delay_us));

    std::vector<uint8_t> rx(real_response_rx_size(), 0);
    ret = -1;
    for (int i = 0; i < cfg_.retry_count; ++i) {
        ret = transport_->read(rx.data(), rx.size());
        if (ret > 0) {
            break;
        }
    }
    if (ret <= 0) {
        ++failed_count_;
        return AcError::SpiTransferFailed;
    }
    if (cfg_.debug_hex) {
        dump_hex("RX", rx.data(), rx.size());
    }

    ParseDebugInfo dbg{};
    const AcError err = parse_real_response(rx.data(), rx.size(), out, cfg_.rx_offset,
                                            cfg_.debug_hex ? &dbg : nullptr);
    if (err != AcError::Ok) {
        ++failed_count_;
        if (cfg_.debug_hex) {
            std::fprintf(stderr,
                         "[spi-ac] parse err=%s offset=%d datalen=%u "
                         "crc_calc=0x%04X crc_recv=0x%04X datalen_crc=%d\n",
                         to_string(err), dbg.rx_offset, dbg.datalen, dbg.calc_crc,
                         dbg.recv_crc, dbg.used_datalen_crc ? 1 : 0);
        }
    }
    return err;
}

}  // namespace spi_ac
