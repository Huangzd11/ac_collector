#include "spi_ac/transport.hpp"

#include <algorithm>
#include <cstring>

namespace spi_ac {

void MockSpiTransport::set_read_payload(std::vector<uint8_t> payload) {
    read_payload_ = std::move(payload);
}

bool MockSpiTransport::open() {
    open_ = true;
    return true;
}

void MockSpiTransport::close() { open_ = false; }

bool MockSpiTransport::is_open() const { return open_; }

int MockSpiTransport::write(const uint8_t* buf, std::size_t count) {
    if (!open_) {
        return -1;
    }
    last_write_.assign(buf, buf + count);
    return write_result_ > 0 ? write_result_ : static_cast<int>(count);
}

int MockSpiTransport::read(uint8_t* buf, std::size_t count) {
    if (!open_) {
        return -1;
    }
    if (read_result_ < 0) {
        return -1;
    }
    const std::size_t n = std::min(count, read_payload_.size());
    if (n > 0) {
        std::memcpy(buf, read_payload_.data(), n);
    }
    if (count > n) {
        std::memset(buf + n, 0, count - n);
    }
    return read_result_ > 0 ? read_result_ : static_cast<int>(count);
}

std::unique_ptr<ISpiTransport> make_mock_transport() {
    return std::make_unique<MockSpiTransport>();
}

}  // namespace spi_ac
