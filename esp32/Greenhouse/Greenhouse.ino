#include <Arduino.h>
#include "Communication.h"
#include "GreenhouseNetwork.h"
#include "WebControl.h"

static bool NetworkReady;
static uint32_t LastNetworkMessage;

// 上电或复位后执行一次，在这里初始化各个功能模块。
void setup()
{
    Communication_Init();
    NetworkReady = Network_Init();
    if (NetworkReady) WebControl_Init();
}

// 初始化完成后持续循环，在这里调用各个模块的处理函数。
void loop()
{
    Communication_Task();
    if (NetworkReady) WebControl_Task();
    // 周期输出访问入口，USB监视器稍后打开也能看到。
    if (Serial && millis() - LastNetworkMessage >= 10000u) {
        LastNetworkMessage = millis();
        if (NetworkReady) {
            Serial.printf("WIFI AP Greenhouse http://192.168.4.1 clients=%u\n",
                          Network_GetClientCount());
            Network_PrintStatus();
        }
        else Serial.println("WIFI AP START FAILED");
    }
}
