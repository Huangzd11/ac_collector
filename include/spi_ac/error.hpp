#pragma once

namespace spi_ac {

/** 采集错误码 */
enum class AcError {
    Ok = 0,
    DeviceOpenFailed,
    SpiTransferFailed,
    CrcMismatch,
    FrameMismatch,
};

inline const char* to_string(AcError e) {
    switch (e) {
        case AcError::Ok: return "ok";
        case AcError::DeviceOpenFailed: return "device_open_failed";
        case AcError::SpiTransferFailed: return "spi_transfer_failed";
        case AcError::CrcMismatch: return "crc_mismatch";
        case AcError::FrameMismatch: return "frame_mismatch";
        default: return "unknown";
    }
}

}  // namespace spi_ac
