#include "itransport.hpp"

namespace edgeprobe {

SerialSession::SerialSession(uint32_t baudrate) : baudrate_(baudrate) {}

bool SerialSession::open(const std::string& port_name) {
    port_name_ = port_name;
    opened_ = !port_name.empty();
    if (on_state_) on_state_(opened_, opened_ ? "Serial opened" : "Invalid port");
    return opened_;
}

void SerialSession::close() {
    opened_ = false;
    if (on_state_) on_state_(false, "Serial closed");
}

bool SerialSession::write_bytes(const std::vector<uint8_t>& data) {
    return opened_ && !data.empty();
}

void SerialSession::inject_rx_for_test(const std::vector<uint8_t>& data) {
    if (opened_ && on_bytes_) on_bytes_(data);
}

bool TcpClientSession::open(const std::string& host_port) {
    endpoint_ = host_port;
    connected_ = !host_port.empty();
    if (on_state_) on_state_(connected_, connected_ ? "TCP connected" : "Invalid endpoint");
    return connected_;
}

void TcpClientSession::close() {
    connected_ = false;
    if (on_state_) on_state_(false, "TCP disconnected");
}

bool TcpClientSession::write_bytes(const std::vector<uint8_t>& data) {
    return connected_ && !data.empty();
}

} // namespace edgeprobe
