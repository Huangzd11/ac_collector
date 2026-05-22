#include "spi_ac/protocol.hpp"

#include <cstring>

#include "spi_ac/crc.hpp"
#include "spi_ac/time.hpp"

namespace spi_ac {

namespace {

constexpr int kMaxRxOffsetScan = 4;

template <typename T>
bool in_range(const uint8_t* base, std::size_t total, const T* ptr, std::size_t size) {
    const auto* p = reinterpret_cast<const uint8_t*>(ptr);
    return p >= base && (p + size) <= (base + total);
}

/** 应答帧 CRC 字节数（网关实测：datalen=820 时 6+820-2=824） */
std::size_t real_crc_wire_size(uint16_t datalen) {
    if (datalen < 2) {
        return 0;
    }
    return 6u + datalen - 2u;
}

std::size_t real_response_wire_size(uint16_t datalen) {
    return 6u + datalen + 2u;
}

bool verify_real_crc(const AcRealResponse* resp, uint16_t& calc_out, bool& used_datalen) {
    used_datalen = true;

    if (resp->datalen >= 2 && resp->datalen <= sizeof(AcRealData)) {
        const std::size_t n = real_crc_wire_size(resp->datalen);
        calc_out            = sum_crc16(reinterpret_cast<const uint8_t*>(resp), n);
        if (calc_out == resp->crc) {
            return true;
        }
    }

    used_datalen = false;
    calc_out     = sum_crc16(reinterpret_cast<const uint8_t*>(resp),
                            sizeof(AcRealResponse) - sizeof(resp->crc));
    return calc_out == resp->crc;
}

bool header_matches(const AcRealResponse* resp) {
    return resp->addr == kAddrJc && resp->fc == kFcRead && resp->di == kDiReal;
}

bool try_parse_at(const uint8_t* rx, std::size_t rx_size, int offset, AcRealData& out,
                  ParseDebugInfo* dbg) {
    if (offset < 0) {
        return false;
    }

    const auto* hdr = reinterpret_cast<const AcRealResponse*>(rx + offset);
    if (rx_size < static_cast<std::size_t>(offset) + 6u) {
        return false;
    }
    const std::size_t need = real_response_wire_size(hdr->datalen);
    if (rx_size < static_cast<std::size_t>(offset) + need) {
        return false;
    }

    const auto* resp = hdr;
    if (!in_range(rx, rx_size, resp, need)) {
        return false;
    }

    uint16_t calc = 0;
    bool used_dl  = false;
    if (!verify_real_crc(resp, calc, used_dl)) {
        if (dbg) {
            dbg->rx_offset        = offset;
            dbg->calc_crc         = calc;
            dbg->recv_crc         = resp->crc;
            dbg->datalen          = resp->datalen;
            dbg->used_datalen_crc = used_dl;
        }
        return false;
    }
    if (!header_matches(resp)) {
        return false;
    }

    out = resp->real;
    if (dbg) {
        dbg->rx_offset        = offset;
        dbg->calc_crc         = calc;
        dbg->recv_crc         = resp->crc;
        dbg->datalen          = resp->datalen;
        dbg->used_datalen_crc = used_dl;
    }
    return true;
}

}  // namespace

void build_read_request(AcRealRequest& req) {
    req.head    = kFrmHead;
    req.addr    = kAddrJc;
    req.fc      = kFcRead;
    req.di      = kDiReal;
    req.datalen = sizeof(AcTime3);
    req.end     = kFrmEnd;
    fill_ac_time(req.tm);
    req.crc = sum_crc16(reinterpret_cast<const uint8_t*>(&req),
                       sizeof(AcRealRequest) - sizeof(req.end) - sizeof(req.crc));
}

std::size_t real_response_rx_size() { return sizeof(AcRealResponse) + 1; }

int detect_real_response_offset(const uint8_t* rx, std::size_t rx_size) {
    const int order[] = {1, 0, 2, 3};
    for (int off : order) {
        if (off > kMaxRxOffsetScan) {
            break;
        }
        AcRealData tmp{};
        if (try_parse_at(rx, rx_size, off, tmp, nullptr)) {
            return off;
        }
    }
    return -1;
}

AcError parse_real_response(const uint8_t* rx, std::size_t rx_size, AcRealData& out,
                            int rx_offset, ParseDebugInfo* dbg) {
    if (rx_size < sizeof(AcRealResponse)) {
        return AcError::FrameMismatch;
    }

    AcRealData tmp{};
    if (rx_offset < 0) {
        const int auto_off = detect_real_response_offset(rx, rx_size);
        if (auto_off >= 0 && try_parse_at(rx, rx_size, auto_off, tmp, dbg)) {
            out = tmp;
            return AcError::Ok;
        }
    } else if (try_parse_at(rx, rx_size, rx_offset, tmp, dbg)) {
        out = tmp;
        return AcError::Ok;
    }

    const int auto_off = detect_real_response_offset(rx, rx_size);
    if (auto_off >= 0 && rx_offset >= 0 && auto_off != rx_offset) {
        if (try_parse_at(rx, rx_size, auto_off, tmp, dbg)) {
            out = tmp;
            return AcError::Ok;
        }
    }

    if (dbg && rx_size > 0) {
        const int off = (rx_offset >= 0 && rx_size > static_cast<std::size_t>(rx_offset))
                            ? rx_offset
                            : 0;
        const auto* resp = reinterpret_cast<const AcRealResponse*>(rx + off);
        dbg->rx_offset = off;
        dbg->recv_crc  = resp->crc;
        dbg->datalen   = resp->datalen;
        uint16_t calc  = 0;
        bool used_dl   = false;
        verify_real_crc(resp, calc, used_dl);
        dbg->calc_crc         = calc;
        dbg->used_datalen_crc = used_dl;
    }

    if (rx_size >= static_cast<std::size_t>(rx_offset) + sizeof(AcRealResponse)) {
        const auto* resp = reinterpret_cast<const AcRealResponse*>(rx + rx_offset);
        uint16_t calc    = 0;
        bool used_dl     = false;
        verify_real_crc(resp, calc, used_dl);
        if (calc != resp->crc) {
            return AcError::CrcMismatch;
        }
        return AcError::FrameMismatch;
    }
    return AcError::FrameMismatch;
}

}  // namespace spi_ac
