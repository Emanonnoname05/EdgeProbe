#include "frame_unpacker.hpp"
#include <algorithm>
#include <cstring>
#include <sstream>

namespace edgeprobe {

FrameUnpacker::FrameUnpacker(BinaryFrameSchema schema) : schema_(std::move(schema)) {}

uint16_t FrameUnpacker::crc16_modbus(const uint8_t* data, size_t len) {
    uint16_t crc = 0xFFFFU;
    for (size_t i = 0; i < len; ++i) {
        crc ^= data[i];
        for (int b = 0; b < 8; ++b) {
            crc = (crc & 1U) ? static_cast<uint16_t>((crc >> 1) ^ 0xA001U)
                             : static_cast<uint16_t>(crc >> 1);
        }
    }
    return crc;
}

double FrameUnpacker::decode_field(const uint8_t* frame_ptr, const BinaryFieldRule& rule) const {
    const uint8_t* p = frame_ptr + rule.offset;
    auto read_u16 = [&]() -> uint16_t {
        return rule.big_endian
            ? static_cast<uint16_t>((p[0] << 8) | p[1])
            : static_cast<uint16_t>(p[0] | (p[1] << 8));
    };
    auto read_u32 = [&]() -> uint32_t {
        if (rule.big_endian) {
            return (uint32_t(p[0]) << 24) | (uint32_t(p[1]) << 16) | (uint32_t(p[2]) << 8) | uint32_t(p[3]);
        }
        return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
    };

    double raw = 0.0;
    switch (rule.type) {
        case FieldDataType::Int16:
            raw = static_cast<double>(static_cast<int16_t>(read_u16()));
            break;
        case FieldDataType::UInt16:
            raw = static_cast<double>(read_u16());
            break;
        case FieldDataType::Int32:
            raw = static_cast<double>(static_cast<int32_t>(read_u32()));
            break;
        case FieldDataType::Float32: {
            uint32_t u = read_u32();
            float f = 0.0f;
            std::memcpy(&f, &u, sizeof(f));
            raw = static_cast<double>(f);
            break;
        }
    }
    return raw * rule.scale;
}

std::vector<std::unordered_map<std::string, double>>
FrameUnpacker::feed_bytes(const std::vector<uint8_t>& chunk) {
    std::vector<std::unordered_map<std::string, double>> results;
    rx_buffer_.insert(rx_buffer_.end(), chunk.begin(), chunk.end());

    while (rx_buffer_.size() >= schema_.fixed_length && schema_.fixed_length > 2) {
        auto it = std::search(rx_buffer_.begin(), rx_buffer_.end(),
                              schema_.header.begin(), schema_.header.end());
        if (it == rx_buffer_.end()) {
            rx_buffer_.clear();
            break;
        }
        if (it != rx_buffer_.begin()) {
            rx_buffer_.erase(rx_buffer_.begin(), it);
        }
        if (rx_buffer_.size() < schema_.fixed_length) {
            break; /* 半包：等待后续字节拼帧 */
        }

        bool valid = true;
        if (schema_.verify_crc16) {
            size_t n = schema_.fixed_length;
            uint16_t rx_crc = static_cast<uint16_t>(rx_buffer_[n - 2] | (rx_buffer_[n - 1] << 8));
            valid = (crc16_modbus(rx_buffer_.data(), n - 2) == rx_crc);
        }

        if (valid) {
            std::unordered_map<std::string, double> row;
            for (const auto& f : schema_.fields) {
                row[f.name] = decode_field(rx_buffer_.data(), f);
            }
            results.push_back(std::move(row));
            rx_buffer_.erase(rx_buffer_.begin(), rx_buffer_.begin() + schema_.fixed_length);
        } else {
            /* CRC 校验失败，仅滑过 1 字节继续寻找真帧头 */
            rx_buffer_.erase(rx_buffer_.begin());
        }
    }
    return results;
}

std::vector<double> FrameUnpacker::parse_csv_line(const std::string& line) {
    std::vector<double> vals;
    std::stringstream ss(line);
    std::string item;
    while (std::getline(ss, item, ',')) {
        try {
            vals.push_back(std::stod(item));
        } catch (...) {}
    }
    return vals;
}

} // namespace edgeprobe
