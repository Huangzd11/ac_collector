#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace spi_ac {

/** SPI 传输抽象（便于 Mock 与 Linux spidev 切换） */
class ISpiTransport {
public:
    virtual ~ISpiTransport() = default;

    virtual bool open() = 0;
    virtual void close() = 0;
    virtual bool is_open() const = 0;

    /** 只写 */
    virtual int write(const uint8_t* buf, std::size_t count) = 0;

    /** 读写：Tx 填充 0xF8 */
    virtual int read(uint8_t* buf, std::size_t count) = 0;
};

struct SpidevConfig {
    std::string device_path{"/dev/spi-ac"};
    uint8_t  mode{1};       ///< SPI_MODE_1
    uint32_t speed_hz{9600};
    uint8_t  bits_per_word{8};
};

/** Linux /dev/spi-ac 实现 */
class LinuxSpidevTransport : public ISpiTransport {
public:
    explicit LinuxSpidevTransport(SpidevConfig cfg);
    ~LinuxSpidevTransport() override;

    bool open() override;
    void close() override;
    bool is_open() const override;
    int write(const uint8_t* buf, std::size_t count) override;
    int read(uint8_t* buf, std::size_t count) override;

private:
    SpidevConfig cfg_;
    int fd_{-1};
};

/** 测试用 Mock：根据最近一次写请求返回预置应答 */
class MockSpiTransport : public ISpiTransport {
public:
    void set_write_result(int ret) { write_result_ = ret; }
    void set_read_result(int ret) { read_result_ = ret; }
    void set_read_payload(std::vector<uint8_t> payload);

    bool open() override;
    void close() override;
    bool is_open() const override;
    int write(const uint8_t* buf, std::size_t count) override;
    int read(uint8_t* buf, std::size_t count) override;

    std::vector<uint8_t> last_write() const { return last_write_; }

private:
    bool open_{false};
    int write_result_{0};
    int read_result_{0};
    std::vector<uint8_t> last_write_;
    std::vector<uint8_t> read_payload_;
};

std::unique_ptr<ISpiTransport> make_linux_transport(SpidevConfig cfg);
std::unique_ptr<ISpiTransport> make_mock_transport();

}  // namespace spi_ac
