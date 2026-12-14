# ESP32 工程

入口：Greenhouse.ino。已加入Stm32Link串口底层模块并在setup中初始化，尚未加入通信协议、Wi-Fi或网页业务。

## 已配置环境

- Arduino IDE 2.3.11。
- Espressif Systems ESP32 开发板支持包 4.0.0。
- 开发板：ESP32C3 Dev Module。
- USB CDC On Boot：Enabled。
- sketch.yaml 保存默认编译目标，默认端口COM5，重新插拔后以电脑实际识别结果为准。

## 打开与编译

在 Arduino IDE 打开本目录的 Greenhouse.ino，确认开发板后点击“验证”编译。
使用arduino-cli编译ESP32-C3目标。
编译通过只说明工具链与最小工程可用，尚未进行 USB 烧录和实物功能验证。

## 后续模块

Stm32Link（串口底层）已加入。后续按功能添加Network（Wi-Fi）、WebControl（网页接口）与WebPage（页面内容）。

## 当前串口接线

- ESP32 GPIO5（RX）接STM32 PB10（USART3 TX）。
- ESP32 GPIO6（TX）接STM32 PB11（USART3 RX）。
- GND共地，两端115200波特率、8位数据、无校验、1位停止位。
- PA4/PA5属于步进电机驱动，ESP32通信线不能接这两个引脚。
- Config.h集中放ESP32引脚及波特率，Stm32Link.cpp实现UART1初始化和非阻塞单字节收发。
- 主程序目前只初始化串口，没有自动发送命令，也没有控制STM32电机的业务协议。
- 代码配置及编译不代表双板通信已经实测；新版本尚未烧录。
