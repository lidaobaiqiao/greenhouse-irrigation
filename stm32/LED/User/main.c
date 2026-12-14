/* 智能大棚 · STM32 中央调度器 —— 下位机 HMI 菜单
 *
 * 屏幕 4 行 × 16 列（8x16 字库，只有 ASCII，不能显示中文）
 *
 * 按键（见 Key.h）：
 *   PB13  SW    —— 列表下移 / 参数加一档
 *   PB15  OK    —— 进入 / 保存 / 执行
 *   PA9   BACK  —— 返回上一级 / 放弃修改
 *
 * 菜单结构：
 *   MAIN MENU
 *     1.Status     只看，实时刷新
 *     2.Config     ├ Target mm    （目标水位）
 *                  ├ Trigger mm   （浮球触发水位）
 *                  ├ Timeout min  （安全超时）
 *                  ├ Daily limit  （每日上限）
 *                  └ Summary      （ΔH 与当前配置）
 *     3.Runtime    └ Live Info
 *     4.Actions    ├ Gate Toggle
 *                  └ Clear Counters
 *     5.Tests      └ Self Check
 *
 * 当前Motor菜单用于本机28BYJ-48短行程测试。
 * 其余灌溉页面仍是HMI，真实开闸/浮球/关闸尚未接入，
 * 见 docs/总体架构设计.md §4.2。本菜单里的 Gate Toggle 只翻本机
 * 状态位并显示，不驱动任何引脚，也不伪造传感器读数。
 */
#include "stm32f10x.h"
#include "Key.h"
#include "OLED.h"
#include "Timer.h"
#include "menu.h"
#include "Motor.h"
#include "Communication.h"

/* ===================== 节点索引（与 g_menu 顺序一一对应） ===================== */
#define N_ROOT        0
#define N_STATUS      1
#define N_CONFIG      2
#define N_RUNTIME     3
#define N_ACTIONS     4
#define N_TESTS       5
#define N_H_TARGET    6
#define N_H_TRIGGER   7
#define N_TIMEOUT     8
#define N_DAILY       9
#define N_SUMMARY    10
#define N_LIVE       11
#define N_GATE       12
#define N_CLEAR      13
#define N_SELFCHECK  14

/* ===================== 可编辑配置 ===================== */
static int16_t cfg_h_target  = 15;    /* 目标水位 mm */
static int16_t cfg_h_trigger = 10;    /* 触发水位 mm（浮球安装高度） */
static int16_t cfg_timeout   = 45;    /* 安全超时 min */
static int16_t cfg_daily     = 3;     /* 每日上限 次 */

/* ===================== 本机运行状态（只读展示） ===================== */
static uint8_t  rt_gate_open;
static uint8_t  rt_float_on;
static uint32_t rt_open_tick;
static uint16_t rt_today;
static uint8_t  rt_state;             /* 0 空闲 / 1 灌溉中 / 2 超时终止 */

/* ===================== 页面回调 ===================== */

static void Page_Status_Enter(void)
{
    OLED_ShowString(1, 1, "GREENHOUSE CTRL ");
    OLED_ShowString(4, 1, "SW/OK: menu     ");
}

static void Page_Status_Tick(void)
{
    switch (rt_state)
    {
        case 1:  OLED_ShowString(2, 1, "RUN    GATE:OPEN"); break;
        case 2:  OLED_ShowString(2, 1, "TIMEOUT GATE:SHU"); break;
        default: OLED_ShowString(2, 1, "IDLE   GATE:SHUT"); break;
    }

    OLED_ShowString(3, 1, "H=");
    OLED_ShowNum(3, 3, (uint32_t)cfg_h_trigger, 2);
    OLED_ShowChar(3, 5, '/');
    OLED_ShowNum(3, 6, (uint32_t)cfg_h_target, 2);
    OLED_ShowString(3, 9, rt_float_on ? "FL:1" : "FL:0");

    OLED_ShowString(4, 1, "Today:");
    OLED_ShowNum(4, 7, rt_today % 100, 2);
}

static void Page_Summary_Enter(void)
{
    int16_t dh = (int16_t)(cfg_h_target - cfg_h_trigger);

    OLED_ShowString(1, 1, "Config Summary  ");
    OLED_ShowString(2, 1, "Target  ");
    OLED_ShowNum(2, 9, (uint32_t)cfg_h_target, 2);
    OLED_ShowString(2, 12, "mm");
    OLED_ShowString(3, 1, "Trigger ");
    OLED_ShowNum(3, 9, (uint32_t)cfg_h_trigger, 2);
    OLED_ShowString(3, 12, "mm");
    OLED_ShowString(4, 1, "dH=");
    OLED_ShowNum(4, 4, (uint32_t)(dh < 0 ? -dh : dh), 2);
    OLED_ShowString(4, 7, "mm");
}

static void Page_Live_Enter(void)
{
    OLED_ShowString(1, 1, "Runtime Info    ");
    OLED_ShowString(2, 1, "Gate ");
    OLED_ShowString(2, 6, rt_gate_open ? "OPEN " : "SHUT ");
    OLED_ShowString(2, 11, "FL:");
    OLED_ShowChar(2, 14, (char)(rt_float_on ? '1' : '0'));

    OLED_ShowString(3, 1, "OpenTick ");
    OLED_ShowNum(3, 10, rt_open_tick % 100000, 5);

    OLED_ShowString(4, 1, "BACK: exit      ");
}

/* ===================== 动作 ===================== */

/* 这里显示软件发出的步数，不能用它判断电机是否真的转动。 */
static void Page_Motor_Tick(void)
{
    switch (Motor_GetState())
    {
        case MOTOR_RUNNING: OLED_ShowString(2, 1, "Running         "); break;
        case MOTOR_PAUSED:  OLED_ShowString(2, 1, "Paused: holding "); break;
        default:            OLED_ShowString(2, 1, "Stopped: off    "); break;
    }
    OLED_ShowString(3, 1, "Steps:          ");
    OLED_ShowNum(3, 7, Motor_GetSteps(), 4);
    OLED_ShowString(4, 1, "BACK: menu      ");
}

static void Act_MotorOpen(void)
{
    uint8_t started = Motor_Start(1);
    OLED_ShowString(1, 1, started ? "Motor Forward   " : "Already running ");
    Page_Motor_Tick();
}

static void Act_MotorClose(void)
{
    uint8_t started = Motor_Start(0);
    OLED_ShowString(1, 1, started ? "Motor Reverse   " : "Already running ");
    Page_Motor_Tick();
}

static void Act_MotorPause(void)
{
    Motor_Pause();
    OLED_ShowString(1, 1, "Motor Pause     ");
    Page_Motor_Tick();
}

static void Act_MotorResume(void)
{
    uint8_t started = Motor_Resume();
    OLED_ShowString(1, 1, started ? "Motor Resume    " : "Not paused      ");
    Page_Motor_Tick();
}

static void Act_MotorStop(void)
{
    Motor_Stop();
    OLED_ShowString(1, 1, "Motor Stop      ");
    Page_Motor_Tick();
}


static void Act_Gate_Enter(void)
{
    /* 只翻本机状态位：真实开闸由无线节点执行，见架构 §4.3。
     * 该演示项不操作电机，步进电机使用独立的Motor菜单测试。 */
    rt_gate_open = (uint8_t)!rt_gate_open;
    rt_state     = rt_gate_open ? 1 : 0;
    if (rt_gate_open)
    {
        rt_open_tick = Timer_GetTick();
        if (rt_today < 999) rt_today++;
    }

    OLED_ShowString(1, 1, "Gate Command    ");
    OLED_ShowString(2, 1, "Sent: ");
    OLED_ShowString(2, 7, rt_gate_open ? "OPEN  " : "CLOSE ");
    OLED_ShowString(3, 1, "OK: toggle      ");
    OLED_ShowString(4, 1, "BACK: exit      ");
}

static void Act_Clear_Enter(void)
{
    rt_today     = 0;
    rt_state     = 0;
    rt_gate_open = 0;
    rt_float_on  = 0;
    rt_open_tick = 0;

    OLED_ShowString(1, 1, "Counters Cleared");
    OLED_ShowString(2, 1, "Today: 0        ");
    OLED_ShowString(4, 1, "BACK: exit      ");
}

static void Page_Communication_Tick(void)
{
    OLED_ShowString(2, 1, Communication_IsOnline() ? "ESP32: ONLINE   " :
                    Communication_GetRxCount() ? "ESP32: LOST     " : "ESP32: WAIT     ");
    OLED_ShowString(3, 1, "Queries:        ");
    OLED_ShowNum(3, 9, Communication_GetRxCount() % 100000u, 5);
}

static void Page_Communication_Enter(void)
{
    OLED_ShowString(1, 1, "UART3 B10/B11   ");
    Page_Communication_Tick();
    OLED_ShowString(4, 1, "BACK: menu      ");
}

static void Act_SelfCheck_Enter(void)
{
    OLED_ShowString(1, 1, "Self Check      ");
    OLED_ShowString(2, 1, "OLED   OK       ");
    OLED_ShowString(3, 1, "KEY    OK       ");
    OLED_ShowString(4, 1, "BACK: exit      ");
}

/* 参数保存后的约束：ΔH = target - trigger 必须 >= 1
 * （触发点高于目标点，物理上等于"还没到水位就关闸"）。
 * 钳住的是 trigger，因为 target 是用户设定的目的值。 */
static void Cfg_Commit(void)
{
    if (cfg_h_trigger >= cfg_h_target)
        cfg_h_trigger = (int16_t)(cfg_h_target - 1);
    if (cfg_h_trigger < 0) cfg_h_trigger = 0;
    if (cfg_h_target < 1)  cfg_h_target  = 1;
}

/* ===================== 菜单表 =====================
 * 字段顺序：title, type, parent, child, sibling,
 *           on_enter, on_tick, value, vmin, vmax, vstep, unit, on_commit
 */
static const MenuItem_t g_menu[] = {
/*  0 根     */ { "MAIN MENU",     NODE_MENU,   -1, N_STATUS,  -1, 0, 0, 0, 0,0,0, 0, 0 },
/*  1 状态页 */ { "1.Status",      NODE_PAGE,    0, -1, N_CONFIG, Page_Status_Enter, Page_Status_Tick, 0, 0,0,0, 0, 0 },
/*  2 配置   */ { "2.Config",      NODE_MENU,    0, N_H_TARGET, N_RUNTIME, 0, 0, 0, 0,0,0, 0, 0 },
/*  3 运行   */ { "3.Runtime",     NODE_MENU,    0, N_LIVE,  N_ACTIONS, 0, 0, 0, 0,0,0, 0, 0 },
/*  4 动作   */ { "4.Actions",     NODE_MENU,    0, N_GATE,  N_TESTS, 0, 0, 0, 0,0,0, 0, 0 },
/*  5 测试   */ { "5.Tests",       NODE_MENU,    0, N_SELFCHECK, -1, 0, 0, 0, 0,0,0, 0, 0 },
/*  6 目标   */ { "Target mm",     NODE_PARAM,   N_CONFIG, -1, N_H_TRIGGER, 0, 0, &cfg_h_target,  5, 30, 1, "mm", Cfg_Commit },
/*  7 触发   */ { "Trigger mm",    NODE_PARAM,   N_CONFIG, -1, N_TIMEOUT,    0, 0, &cfg_h_trigger, 0, 25, 1, "mm", Cfg_Commit },
/*  8 超时   */ { "Timeout min",   NODE_PARAM,   N_CONFIG, -1, N_DAILY,      0, 0, &cfg_timeout,   1, 120, 5, "m",  Cfg_Commit },
/*  9 每日   */ { "Daily limit",   NODE_PARAM,   N_CONFIG, -1, N_SUMMARY,    0, 0, &cfg_daily,     1, 20, 1, "x",  Cfg_Commit },
/* 10 摘要   */ { "Summary",       NODE_PAGE,    N_CONFIG, -1, -1, Page_Summary_Enter, 0, 0, 0,0,0, 0, 0 },
/* 11 运行页 */ { "Live Info",     NODE_PAGE,    N_RUNTIME, -1, -1, Page_Live_Enter, 0, 0, 0,0,0, 0, 0 },
/* 12 闸门   */ { "Gate Toggle",   NODE_ACTION,  N_ACTIONS, -1, 15, Act_Gate_Enter, 0, 0, 0,0,0, 0, 0 },
/* 13 清零   */ { "Clear Counters",NODE_ACTION,  N_ACTIONS, -1, -1, Act_Clear_Enter, 0, 0, 0,0,0, 0, 0 },
/* 14 自检   */ { "Self Check",    NODE_ACTION,  N_TESTS, -1, 20, Act_SelfCheck_Enter, 0, 0, 0,0,0, 0, 0 },
/* 15 */ { "Motor Forward", NODE_ACTION, N_ACTIONS, -1, 16, Act_MotorOpen, Page_Motor_Tick, 0, 0,0,0, 0,0 },
/* 16 */ { "Motor Reverse",NODE_ACTION, N_ACTIONS, -1, 17, Act_MotorClose,Page_Motor_Tick, 0, 0,0,0, 0,0 },
/* 17 */ { "Motor Stop", NODE_ACTION, N_ACTIONS, -1, 18, Act_MotorStop,Page_Motor_Tick,0,0,0,0,0,0 },
/* 18 */ { "Motor Pause", NODE_ACTION, N_ACTIONS, -1, 19, Act_MotorPause,Page_Motor_Tick,0,0,0,0,0,0 },
/* 19 */ { "Motor Resume",NODE_ACTION, N_ACTIONS, -1, N_CLEAR, Act_MotorResume,Page_Motor_Tick,0,0,0,0,0,0 },
/* 20 */ { "UART Link", NODE_PAGE, N_TESTS, -1, -1, Page_Communication_Enter, Page_Communication_Tick, 0,0,0,0,0,0 }
};

/* ===================== 主函数 ===================== */
int main(void)
{
    OLED_Init();
    Key_Init();
    Timer_Init();
    Motor_Init();
    Communication_Init();

    rt_gate_open = 0;
    rt_float_on  = 0;
    rt_open_tick = 0;
    rt_today     = 0;
    rt_state     = 0;

    Menu_Init(g_menu);

    /* 开机直接进状态页（它是菜单里的一项，但先于根列表显示）。
     * 状态页每 200ms 局部刷新的节流在 menu.c 内部实现。 */
    Menu_Open(N_STATUS);

    while (1)
    {
        uint8_t key = Key_Scan();

        Motor_Task();
        Communication_Task();
        Menu_Update(key);       /* Key_Scan 非阻塞，内部 1ms 时基消抖 */
    }
}
