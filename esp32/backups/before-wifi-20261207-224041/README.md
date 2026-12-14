# ESP32 通信工程

入口Greenhouse.ino只调用Communication_Init和Communication_Task。

## 文件职责

- Config.h：GPIO5为RX、GPIO6为TX，115200波特率。
- Stm32Link.cpp/.h：UART1底层非阻塞字节及整帧收发。
- LinkProtocol.h：帧编码、CRC校验、逐字节接收；与STM32同名文件保持一致。
- Communication.cpp/.h：周期查询、ACK及超时重发、电机软件状态接收、USB日志。

## 接线和烧录

ESP32 GPIO5(RX)接STM32 PB10(USART3 TX)。
ESP32 GPIO6(TX)接STM32 PB11(USART3 RX)。GND共地。
Arduino IDE开发板ESP32C3 Dev Module，USB CDC On Boot=Enabled，当前端口COM5。
ESP32支持包4.0.0。STM32用Keil5标准外设库工程。

## 当前行为

ESP32每2秒查询STM32，500ms未收到ACK时重发原序号，最多重发3次。
STM32查询应答并回报电机软件状态，每1秒也主动回报一次。
STM32没有收到有效查询超过10秒、或ESP32没有收到状态超过10秒，各自标记失联。
丢失连接不改变本地电机运行行为。USB日志只在电脑打开串口时输出，不影响UART通信。
当前不接受任何远程电机动作或灌溉命令，因此查询重发不产生动作副作用。

打开COM5串口监视器，波特率115200，可以看到STM32 ACK和STM32 ONLINE消息。
STM32 OLED进入5.Tests -> UART Link，显示ONLINE/WAIT/LOST和收到的查询次数。

## 验证结果

2026-12-07两端已编译、烧录并校验成功。
修正在线状态计时后，连续15秒实际USB日志中收到查询序号5至11的7次成功应答和持续状态回报，没有LINK LOST或QUERY TIMEOUT。
日志：E:/作业项目/docs/通信联调记录.log。
尚未验证电机运动期间通信、断线重连、CRC故障注入；Wi-Fi和网页尚未实现。
