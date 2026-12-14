# ESP32手机控制工程

更新：2026-12-09。当前为实际电机控制版本，旧的“只接收、不执行”页面已被替代。
设计总览见[设计基线V9](../../docs/当前设计与实现_V9.md)，串口定义见[协议V2](../../docs/串口协议_当前实现.md)。

## 手机使用

| 项目 | 当前值 |
|---|---|
| 热点 | Greenhouse |
| 开发测试密码 | Greenhouse123 |
| 浏览器地址 | http://192.168.4.1 |
| 模式 | 手机直连ESP32热点，不需要路由器，不提供互联网 |
| 页面 | 五种电机操作、连接状态、STM32应答与软件步数 |

手机显示无互联网时选择保持连接。进入页面后等“在线 · 控制就绪”再操作。
正转、反转各2048半步约半圈；暂停保持位置，继续走剩余步数，停止关闭输出。
网页显示等待确认、STM32已确认、STM32拒绝或结果未确认。后两者不能显示为成功。
STM32已确认表示其Motor函数已被调用，不是闸门到位或电机未丢步证明。
升级后刷新页面；POST必须携带controlVersion=2，旧演示页无法直接触发实际动作。

## 文件职责

| 文件 | 职责 |
|---|---|
| Greenhouse.ino | 初始化通信、网络、网页并循环调度 |
| Config.h | GPIO5 RX、GPIO6 TX、115200及热点名称密码 |
| Stm32Link.cpp/.h | UART1字节和整帧发送 |
| LinkProtocol.h | 帧、CRC、会话及动作定义，与STM32同名文件保持一致 |
| Communication.cpp/.h | 会话握手、操作排队、匹配ACK、超时重发、状态缓存 |
| Network.cpp/GreenhouseNetwork.h | 热点和实际无线参数日志；头文件避开框架Network.h同名冲突 |
| WebControl.cpp/.h | HTTP校验、调用Communication排队、返回命令状态 |
| WebPage.h | 离线HTML/CSS/JavaScript，按钮和反馈 |

## HTTP接口

- GET `/`：控制页。
- GET `/api/status`：STM32在线、电机状态、软件步数、控制就绪、最近命令ID及结果。
- POST `/api/action`：表单action取forward/reverse/pause/resume/stop，controlVersion=2。
- HTTP 202只说明ESP32接收排队；后续commandState=2才是匹配的STM32成功ACK。
- commandState：0无操作、1等待、2确认、3拒绝、4结果未确认。停止可取代正在等待的旧动作。
- 刷新页面不重发操作，ESP32重启清空网页接收记录。未确认时不能推断动作一定没有执行。

## 联网与串口

热点2.4GHz、信道1、非隐藏、最多4客户端。当前C3 SuperMini将发射功率限制为8.5dBm；实际扫描已发现热点，用户手机访问并操作通过。
GPIO5 RX接STM32 PB10 TX，GPIO6 TX接PB11 RX，GND共地。ESP32不直接连接电机绕组。
ESP32每2秒查询，STM32每秒及应答后报告。500ms无匹配ACK最多重发3次；会话改变取消未确认旧动作并重新握手。10秒无有效对端消息标记失联，不改变STM32已开始的本地动作。

## 开发与验证

Arduino IDE 2.3.11，Espressif ESP32支持包4.0.0；板型ESP32C3 Dev Module，USB CDC On Boot=Enabled。
工程目录与入口文件同名：Greenhouse/Greenhouse.ino。USB数据线用于烧录，联调端口为COM5，换电脑或重插后需重新确认。
代码已编译、烧录校验；实际手机控制9次成功ACK覆盖五种操作，用户实物反馈正常。
日志：[远程控制联调](../../docs/远程控制联调记录.log)、[热点参数](../../docs/WiFi热点_低功率排查.log)。
断线、复位、错误帧及丢ACK重发等故障场景未单独验证。路由器配网、云端、互联网远程访问尚未实现。

旧工程说明保存在[同步前归档](../../docs/历史文档/2026-12-09_同步前/esp32/Greenhouse/README.md)。
