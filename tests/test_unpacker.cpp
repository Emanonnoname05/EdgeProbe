#include <cassert>
#include <iostream>
#include <vector>
#include "itransport.hpp"
#include "frame_unpacker.hpp"

using namespace edgeprobe;

int main() {
    BinaryFrameSchema schema;
    schema.header = {0xAA, 0x55};
    schema.fixed_length = 8;
    schema.verify_crc16 = true;
    schema.fields = {
        {"temp_c", 2, FieldDataType::Int16, false, 0.1},
        {"humi_pct", 4, FieldDataType::UInt16, true, 0.1}
    };

    FrameUnpacker unpacker(schema);

    /* 构造合法帧: AA 55 | temp=256 (00 01 小端) | humi=512 (02 00 大端) | CRC16 */
    std::vector<uint8_t> pkt = {0xAA, 0x55, 0x00, 0x01, 0x02, 0x00};
    uint16_t crc = FrameUnpacker::crc16_modbus(pkt.data(), pkt.size());
    pkt.push_back(static_cast<uint8_t>(crc & 0xFF));
    pkt.push_back(static_cast<uint8_t>(crc >> 8));

    /* 故意在帧前混入垃圾字节 + 分两次半包喂入，验证粘包/半包容错能力 */
    std::vector<uint8_t> part1 = {0xFF, 0x12, pkt[0], pkt[1], pkt[2]};
    std::vector<uint8_t> part2(pkt.begin() + 3, pkt.end());

    assert(unpacker.feed_bytes(part1).empty());
    auto rows = unpacker.feed_bytes(part2);
    assert(rows.size() == 1);
    assert(rows[0]["temp_c"] > 25.59 && rows[0]["temp_c"] < 25.61);
    assert(rows[0]["humi_pct"] > 51.19 && rows[0]["humi_pct"] < 51.21);

    std::cout << "All EdgeProbe C++17 tests passed!\n";
    return 0;
}
