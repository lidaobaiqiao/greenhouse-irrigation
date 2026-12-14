# STM32本地与远程步进电机控制

更新：2026-12-09。当前设计总览见[设计基线V9](../../docs/当前设计与实现_V9.md)。

## 工程与状态

- 主控STM32F103C8T6，Keil5 / ARMCC 5.06 / 标准外设库SPL。
- 工程[LED.uvprojx](LED.uvprojx)，生成 `Objects/LED.axf` 和 `Objects/LED.hex`。
- 控制版本已编译0错误0警告、烧录校验成功。本地电机及手机五种控制由用户实测反馈正常。
- 不在本轮文档同步中修改源码或重新烧录。

## 模块

| 文件 | 职责 |
|---|---|
| User/main.c | 初始化、菜单动作、主循环调度 |
| User/menu.c/.h | 三键导航与页面刷新 |
| User/Communication.c/.h | 会话、重复请求判断、执行Motor函数、应答和状态 |
| Hardware/Esp32Link.c/.h | USART3、中断收发与缓冲 |
| Hardware/LinkProtocol.h | 帧、CRC、命令与结果码；与ESP32版本同步 |
| Hardware/Motor.c/.h | 四相八拍半步、启停暂停继续及软件步数 |
| Hardware/Key.c/.h | PB13/PB15/PA9，内部下拉、高电平按下 |
| Hardware/OLED.c/.h、Timer.c/.h | PB8/PB9软件I²C显示、SysTick毫秒时基 |

目录中保留的LED、蜂鸣器、光敏等旧模块不代表当前主程序正在使用。以main.c初始化和调用为准。

## 接线与操作

OLED SCL=PB8、SDA=PB9。切换PB13、确认PB15、返回PA9，按键另一端接3.3V。
电机驱动IN1/IN2/IN3/IN4依次接PA4/PA5/PA6/PA7，5V电机通过驱动板供电，共地。
ESP32 GPIO5 RX接PB10 USART3 TX，GPIO6 TX接PB11 USART3 RX，115200/8N1。
完整表见[当前接线](../../hardware/WIRING.md)。

`4.Actions`内的Motor Forward、Motor Reverse、Motor Stop、Motor Pause、Motor Resume是实际控制入口。
正反转每次2048半步，目标4ms换相，约半圈；暂停保持相，继续走剩余步数，停止及行程结束关闭相输出。
正在运行时再次启动会被拒绝；暂停时新启动会重新计步。
返回键仅返回菜单，不停止电机。暂停不会自动断电。软件步数不是实际位置测量。

`5.Tests → UART Link`显示ESP32在线状态与查询次数。Gate Toggle仍是演示状态翻转，不驱动实际闸门；Config/Status中的灌溉参数与状态也尚未接成灌溉闭环。

## 通信与验证

当前为[协议V2](../../docs/串口协议_当前实现.md)，USART2 PA2/PA3旧配置已停用。
正常手机控制日志见[远程控制联调记录](../../docs/远程控制联调记录.log)：9次成功ACK覆盖全部五种操作，状态与步数变化相符，用户实物反馈正常。
CRC、重发、去重和会话机制已实现，断线、复位、丢ACK等故障场景尚未单独实测。
当前没有限位闭环、水位采样、自动灌溉或卡滞检测。失联仅改变提示，不自动停止或关闸。

## 烧录

使用ST-Link SWD连接PA13、PA14与GND，开发板须供电；Keil中选择ST-Link Debugger与SW接口。
最后一次控制构建记录为[remote-control-build.log](Objects/remote-control-build.log)。
若提示No target connected，应区分电脑识别ST-Link和ST-Link实际识别芯片；供电切换经验见[调试指南](../../hardware/调试指南.md)。

旧工程说明完整保存在[同步前归档](../../docs/历史文档/2026-12-09_同步前/stm32/LED/README.md)。
