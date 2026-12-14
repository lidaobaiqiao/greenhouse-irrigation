#include "Key.h"
#include "Timer.h"

#define KEY_DEBOUNCE_MS   20    /* 消抖时间 20ms */
#define KEY_LONG_MS       1000  /* 长按判定 1000ms */

/* 单个按键的内部状态机 */
typedef enum {
    KEY_STATE_IDLE  = 0,  /* 松开 */
    KEY_STATE_PRESS = 1,  /* 刚确认按下，待上报 */
    KEY_STATE_HOLD  = 2,  /* 按住中 */
    KEY_STATE_LONG  = 3   /* 长按已上报 */
} KeyState_t;

typedef struct {
    GPIO_TypeDef *port;      /* 按键所在端口（GPIOA / GPIOB） */
    uint16_t      pin;       /* 引脚 */
    uint8_t       stable;    /* 消抖后的稳定电平：1=按下 0=松开 */
    uint8_t       state;     /* 状态机当前状态 */
    uint8_t       long_flag; /* 长按事件是否已上报 */
    uint8_t       debouncing;/* 1=正在消抖计时 */
    uint32_t      debounce_tick; /* 消抖计时起点 */
    uint32_t      press_tick;    /* 按下时刻（tick） */
} KeyDef_t;

static KeyDef_t s_sw;      /* PB13 切换 */
static KeyDef_t s_ok;      /* PB15 确认 */
static KeyDef_t s_back;    /* PA9  返回 */

/* 把一个引脚初始化为下拉输入（按键按下接 3.3V，高电平有效） */
static void Key_InitPin(GPIO_TypeDef *port, uint16_t pin)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Pin   = pin;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(port, &GPIO_InitStructure);
}

static void Key_Bind(KeyDef_t *key, GPIO_TypeDef *port, uint16_t pin)
{
    key->port          = port;
    key->pin           = pin;
    key->stable        = 0;
    key->state         = KEY_STATE_IDLE;
    key->long_flag     = 0;
    key->debouncing    = 0;
    key->debounce_tick = 0;
    key->press_tick    = 0;
}

void Key_Init(void)
{
    /* PA9 在 GPIOA，PB13/PB15 在 GPIOB，两个时钟都要开 */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);

    Key_InitPin(KEY_SW_PORT,   KEY_SW_PIN);
    Key_InitPin(KEY_OK_PORT,   KEY_OK_PIN);
    Key_InitPin(KEY_BACK_PORT, KEY_BACK_PIN);

    Key_Bind(&s_sw,   KEY_SW_PORT,   KEY_SW_PIN);
    Key_Bind(&s_ok,   KEY_OK_PORT,   KEY_OK_PIN);
    Key_Bind(&s_back, KEY_BACK_PORT, KEY_BACK_PIN);
}

/* 处理单个按键，返回该按键触发的事件。mask 为该键“按下”事件位。
 * 消抖基于 Timer_GetTick() 的真实毫秒计时，不依赖调用频率，主循环随意调用即可。
 */
static uint8_t Key_Process(KeyDef_t *key, uint8_t mask)
{
    uint8_t  event = KEY_NONE;
    uint8_t  raw   = (GPIO_ReadInputDataBit(key->port, key->pin) == Bit_SET) ? 1 : 0;
    uint32_t now   = Timer_GetTick();

    /* 1) 消抖：电平变化后等待 KEY_DEBOUNCE_MS 才确认 */
    if (raw != key->stable)
    {
        if (!key->debouncing)                           /* 刚开始变化，记录起点 */
        {
            key->debouncing    = 1;
            key->debounce_tick = now;
        }
        else if (now - key->debounce_tick >= KEY_DEBOUNCE_MS)
        {
            key->stable     = raw;
            key->debouncing = 0;
            if (raw == 1)              /* 确认按下（高电平） */
            {
                key->state      = KEY_STATE_PRESS;
                key->press_tick = now;
                key->long_flag  = 0;
            }
            else                       /* 确认松开 */
            {
                key->state = KEY_STATE_IDLE;
            }
        }
    }
    else
    {
        key->debouncing = 0;
    }

    /* 2) 状态推进，上报事件 */
    switch (key->state)
    {
        case KEY_STATE_PRESS:                 /* 刚按下 → 上报一次“按下” */
            event = mask;
            key->state = KEY_STATE_HOLD;
            break;

        case KEY_STATE_HOLD:                  /* 按住中 → 超过阈值上报“长按” */
            if (!key->long_flag && (now - key->press_tick) >= KEY_LONG_MS)
            {
                key->long_flag = 1;
                event = mask << 1;            /* 长按位 = 按下位的左移一位 */
                key->state = KEY_STATE_LONG;
            }
            break;

        default:
            break;
    }

    return event;
}

uint8_t Key_Scan(void)
{
    uint8_t event = KEY_NONE;
    event |= Key_Process(&s_sw,   KEY_SW_PRESS);
    event |= Key_Process(&s_ok,   KEY_OK_PRESS);
    event |= Key_Process(&s_back, KEY_BACK_PRESS);
    return event;
}
