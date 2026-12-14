# 30×30 灌溉原型：本地与手机电机控制

当前基线：STM32F103C8T6 + ESP32-C3 SuperMini + ULN2003 + 28BYJ-48。文档同步日期：2026-12-09。

**正常操作场景已实测通过**：OLED三键菜单及手机网页均可控制步进电机正转、反转、暂停、继续、停止；两端具备CRC校验、会话握手、应答、重发与去重机制。

目前电机采用2048半步的固定测试行程。机械闸门、开合标定、限位、水位和自动灌溉闭环仍待整合；不能把软件步数视为实际闸门位置。

## 从哪里看

| 内容 | 入口 |
|---|---|
| 当前设计与实现范围 | [设计基线 V9](docs/当前设计与实现_V9.md) · [浏览器阅读版](docs/当前设计与实现_V9.html) |
| 当前接线 | [hardware/WIRING.md](hardware/WIRING.md) |
| 当前通信字节接口 | [串口协议 V2](docs/串口协议_当前实现.md) |
| STM32工程与菜单 | [stm32/LED/README.md](stm32/LED/README.md) |
| ESP32工程与手机页面 | [esp32/Greenhouse/README.md](esp32/Greenhouse/README.md) |
| 当前硬件清单 | [hardware/BOM.md](hardware/BOM.md) |
| 上电、烧录与排查 | [hardware/调试指南.md](hardware/调试指南.md) |
| 本次文档变更 | [2026-12-09同步记录](docs/文档同步记录_2026-12-09.md) |

## 使用

1. 按接线表接好驱动、电机、OLED、按键及两板通信，GND共地。
2. 手机连接热点 **Greenhouse**，开发测试密码 **Greenhouse123**。
3. 浏览器打开 **http://192.168.4.1**；无互联网提示选择保持连接。
4. 页面显示“在线 · 控制就绪”后操作。HTTP接收只是排队，以STM32应答和状态区确认控制结果，实际运动以电机观察为准。
5. 本地OLED进入 `4.Actions`；`5.Tests → UART Link` 是通信状态页，Queries自动增加不是手机点击次数。

## 目录

```text
stm32/LED/        Keil5 + 标准外设库工程
esp32/Greenhouse/ Arduino ESP32-C3工程
hardware/         当前接线、物料、调试说明及历史模型
hardware/3D打印件/ Blender与STL；存在旧电机座、旧绳路和数量冲突，不能直接整套打印
docs/             当前设计、协议、联调日志及历史规划
tools/            辅助工具与页面预览
```

两板当前接线为ESP32 GPIO5(RX)↔STM32 PB10(TX)、GPIO6(TX)↔PB11(RX)，115200/8N1。步进驱动IN1～IN4接PA4～PA7。

V8及更早方案已标注为历史或待复核规划。根目录曾有的ESP32单芯片盆栽、水泵和PlatformIO说明已归档；不存在的 `firmware/` 不再作为工程入口。

下一阶段可并行进行单闸门装配与已购水位模块接口确认、采集显示；随后完成行程标定、限位、多闸门负载及水位闭环。水位部分详见设计基线V9第8节。
