# 当前版本：手机实际控制电机（V2）

热点Greenhouse，密码Greenhouse123，浏览器http://192.168.4.1。升级后必须刷新网页。
网页显示STM32控制就绪后，可操作正转、反转、暂停、继续、停止，实际调用STM32的Motor模块。
正反转2048半步约半圈；未接入闸门位置标定或限位闭环。
HTTP接收、STM32确认和状态回报分开显示，超时显示未确认。
保留C3 SuperMini 8.5dBm热点设置。

Communication负责握手、序号、ACK、重发及状态；WebControl只收网页请求并排队；Stm32Link负责UART。
协议详见E:/作业项目/docs/串口协议_当前实现.md。
已编译、烧录和校验。实际手机操作已捕获9次成功应答，覆盖全部五种操作，且观察到软件状态与步数的对应变化；电机机械动作仍以用户反馈为准。下方为早期阶段历史说明，其中只接收不执行的描述已被本节取代。

---

# ESP32 通信工程

入口Greenhouse.ino负责启动通信、热点和网页，并在循环中调用通信及网页处理。

## 文件职责

- Config.h：GPIO5为RX、GPIO6为TX，115200波特率。
- Stm32Link.cpp/.h：UART1底层非阻塞字节及整帧收发。
- LinkProtocol.h：帧编码、CRC校验、逐字节接收；与STM32同名文件保持一致。
- Communication.cpp/.h：周期查询、ACK及超时重发、电机软件状态接收、USB日志。

- Network.cpp/GreenhouseNetwork.h：创建Wi-Fi热点，固定地址192.168.4.1。头文件避开框架内置Network.h的同名冲突。
- WebControl.cpp/.h：网页与HTTP接口，记录手机请求，当前不执行电机动作。
- WebPage.h：随固件提供的HTML/CSS/JavaScript，所有资源离线可用。

## 手机访问

1. 手机连接热点Greenhouse，密码Greenhouse123。
2. 提示无互联网时选择保持连接。
3. 浏览器输入http://192.168.4.1（HTTP，不是HTTPS）。
4. 点击正转、反转、暂停、继续、停止，页面确认“ESP32已收到”，暂不驱动电机。
5. 设备状态区域显示ESP32和STM32的各自在线状态；断线后显示未知，不用旧值冒充当前状态。

GET /api/status只读。POST /api/action接收action=forward/reverse/pause/resume/stop；返回received=true、executed=false及请求编号。
刷新页面不会重发操作，ESP32重启后接收记录清零。按钮请求期间禁止重复点击，请求4秒超时显示未确认。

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
尚未验证电机运动期间通信、断线重连、CRC故障注入；Wi-Fi热点和网页版本已编译烧录校验成功，实际USB日志确认热点创建成功，并持续收到STM32 ACK和状态。手机端连接、页面和按钮反馈等待实际确认；未切换电脑现有Wi-Fi去连接设备。

## 热点可见性排查

用户反馈手机搜不到热点后，增加读取芯片实际AP配置的日志，并将C3 SuperMini的发射功率限制为8.5dBm。
重新编译烧录校验成功。日志回读SSID=Greenhouse、channel=1、hidden=0、tx_power=8.50dBm。
通过Windows主动发起新扫描，实际发现Greenhouse，BSSID=CC:68:C7:FC:58:81，与ESP32 AP接口一致，信号85%、2.4GHz、信道1、WPA2-Personal。
这确认本次固件的无线热点可以被电脑扫描到；手机连接和HTTP页面仍待实物确认。
同类现象参考：https://github.com/espressif/arduino-esp32/issues/6551 。该问题记录是排查线索，不作为本板硬件故障的诊断结论。

## 按钮反馈可见性

网页不再显示请求编号，点击后以顶部2.5秒提示、按钮高亮及保留的接收结果文字确认操作。
自动轮询不会重复触发操作提示；请求编号仍保留在API和串口日志中便于排查。
此版本已编译、烧录校验并通过页面JavaScript语法检查；手机显示效果待用户刷新页面确认。

本轮用户在实际手机操作验证后反馈“非常好”，与9次控制ACK及状态回报一起作为正常操作场景已通过的记录。断线、复位与丢包故障场景仍未实测。
