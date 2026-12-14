#include <Arduino.h>
#include "Communication.h"

// 上电或复位后执行一次，在这里初始化各个功能模块。
void setup()
{
    Communication_Init();
}

// 初始化完成后持续循环，在这里调用各个模块的处理函数。
void loop()
{
    Communication_Task();
}
