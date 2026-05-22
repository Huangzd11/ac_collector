#include "spi_ac/transport.hpp"

#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <cstring>
#include <vector>

namespace spi_ac {

LinuxSpidevTransport::LinuxSpidevTransport(SpidevConfig cfg) : cfg_(std::move(cfg)) {}

LinuxSpidevTransport::~LinuxSpidevTransport() { close(); }

bool LinuxSpidevTransport::open() {
    if (fd_ >= 0) {
        return true;
    }

    fd_ = ::open(cfg_.device_path.c_str(), O_RDWR);
    if (fd_ < 0) {
        return false;
    }

    uint8_t mode = cfg_.mode;
    uint32_t speed = cfg_.speed_hz;
    uint8_t bits = cfg_.bits_per_word;

    if (ioctl(fd_, SPI_IOC_WR_MODE, &mode) < 0 ||
        ioctl(fd_, SPI_IOC_WR_MAX_SPEED_HZ, &speed) < 0 ||
        ioctl(fd_, SPI_IOC_WR_BITS_PER_WORD, &bits) < 0) {
        close();
        return false;
    }
    return true;
}

void LinuxSpidevTransport::close() {
    if (fd_ >= 0) {
        ::close(fd_);
        fd_ = -1;
    }
}

bool LinuxSpidevTransport::is_open() const { return fd_ >= 0; }

int LinuxSpidevTransport::write(const uint8_t* buf, std::size_t count) {
    if (fd_ < 0) {
        return -1;
    }
    spi_ioc_transfer tr{};
    tr.tx_buf         = reinterpret_cast<unsigned long>(buf);
    tr.len            = static_cast<uint32_t>(count);
    tr.speed_hz       = cfg_.speed_hz;
    tr.bits_per_word  = cfg_.bits_per_word;
    return ioctl(fd_, SPI_IOC_MESSAGE(1), &tr);
}

int LinuxSpidevTransport::read(uint8_t* buf, std::size_t count) {
    if (fd_ < 0) {
        return -1;
    }
    std::vector<uint8_t> tx(count, 0xF8);
    spi_ioc_transfer tr{};
    tr.tx_buf        = reinterpret_cast<unsigned long>(tx.data());
    tr.rx_buf        = reinterpret_cast<unsigned long>(buf);
    tr.len           = static_cast<uint32_t>(count);
    tr.speed_hz      = cfg_.speed_hz;
    tr.bits_per_word = cfg_.bits_per_word;
    return ioctl(fd_, SPI_IOC_MESSAGE(1), &tr);
}

std::unique_ptr<ISpiTransport> make_linux_transport(SpidevConfig cfg) {
    return std::make_unique<LinuxSpidevTransport>(std::move(cfg));
}

}  // namespace spi_ac
