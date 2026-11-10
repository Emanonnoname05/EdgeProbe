# EdgeProbe · 跨平台多协议设备联调与实时波形上位机

面向嵌入式开发板（STM32 / ESP32）、工业传感器与物联网终端联调场景，将串口调试助手、Modbus 读写、多通道实时示波与 MQTT 客户端集成在同一套轻量架构中。

## 快速体验（无需编译即可打开控制台）

直接双击打开 [`web_console/index.html`](./web_console/index.html)，点击右上角 **「开启 STM32 实时模拟联调」**，即可体验实时多通道滚动波形、HEX 收发日志、二进制规则配置、CSV 导出及 MQTT 桥接面板。

## 核心架构

- **C++17 统一传输抽象 (`include/itransport.hpp`)**：抽象 `ITransport` 基类统一 UART 串口、TCP Client/Server、UDP 与 Modbus 会话。
- **规则化二进制拆包引擎 (`src/frame_unpacker.cpp`)**：处理字节流粘包与半包问题，通过 JSON 配置字段偏移、大小端与缩放系数动态提取通道曲线。
- **跨平台构建**：支持 Windows 与 Linux (x64 / ARM64) 通过 CMake 编译核心引擎及单元测试。
