#pragma once
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace edgeprobe {

enum class TransportType {
    SerialUart,
    TcpClient,
    UdpSocket,
    ModbusRtuOverSerial
};

/**
 * @brief 多协议统一异步传输基类：屏蔽 UART / TCP / UDP / Modbus 底层差异
 */
class ITransport {
public:
    using BytesCallback = std::function<void(const std::vector<uint8_t>&)>;
    using StateCallback = std::function<void(bool connected, const std::string& reason)>;

    virtual ~ITransport() = default;
    virtual TransportType type() const = 0;
    virtual bool open(const std::string& endpoint) = 0;
    virtual void close() = 0;
    virtual bool is_open() const = 0;
    virtual bool write_bytes(const std::vector<uint8_t>& data) = 0;

    void set_on_bytes(BytesCallback cb) { on_bytes_ = std::move(cb); }
    void set_on_state(StateCallback cb) { on_state_ = std::move(cb); }

protected:
    BytesCallback on_bytes_;
    StateCallback on_state_;
};

class SerialSession final : public ITransport {
public:
    explicit SerialSession(uint32_t baudrate = 115200);
    TransportType type() const override { return TransportType::SerialUart; }
    bool open(const std::string& port_name) override;
    void close() override;
    bool is_open() const override { return opened_; }
    bool write_bytes(const std::vector<uint8_t>& data) override;
    void inject_rx_for_test(const std::vector<uint8_t>& data);

private:
    uint32_t baudrate_;
    std::string port_name_;
    bool opened_{false};
};

class TcpClientSession final : public ITransport {
public:
    TransportType type() const override { return TransportType::TcpClient; }
    bool open(const std::string& host_port) override;
    void close() override;
    bool is_open() const override { return connected_; }
    bool write_bytes(const std::vector<uint8_t>& data) override;
    void set_auto_reconnect(bool enabled) { auto_reconnect_ = enabled; }

private:
    std::string endpoint_;
    bool connected_{false};
    bool auto_reconnect_{true};
};

} // namespace edgeprobe
