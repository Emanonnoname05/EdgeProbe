#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace edgeprobe {

enum class FieldDataType {
    Int16,
    UInt16,
    Int32,
    Float32
};

struct BinaryFieldRule {
    std::string name;
    size_t offset{0};
    FieldDataType type{FieldDataType::Int16};
    bool big_endian{false};
    double scale{1.0};
};

struct BinaryFrameSchema {
    std::vector<uint8_t> header{0xAA, 0x55};
    size_t fixed_length{0};
    bool verify_crc16{true};
    std::vector<BinaryFieldRule> fields;
};

/**
 * @brief 规则化拆包引擎：处理 TCP/串口粘包与半包，并按字节偏移/大小端/缩放系数动态提取通道数值
 */
class FrameUnpacker {
public:
    explicit FrameUnpacker(BinaryFrameSchema schema);

    /**
     * @brief 喂入原始字节流，返回本次成功拆出的所有通道数据记录
     */
    std::vector<std::unordered_map<std::string, double>> feed_bytes(const std::vector<uint8_t>& chunk);

    /**
     * @brief 辅助解析 CSV 行数据，提取各列数值用于曲线绘制
     */
    static std::vector<double> parse_csv_line(const std::string& line);

    static uint16_t crc16_modbus(const uint8_t* data, size_t len);

private:
    BinaryFrameSchema schema_;
    std::vector<uint8_t> rx_buffer_;
    double decode_field(const uint8_t* frame_ptr, const BinaryFieldRule& rule) const;
};

} // namespace edgeprobe
