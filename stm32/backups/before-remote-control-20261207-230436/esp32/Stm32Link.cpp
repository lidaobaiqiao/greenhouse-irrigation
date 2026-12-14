#include "Stm32Link.h"
#include "Config.h"

void Stm32Link_Init(void)
{
    // UART1负责与STM32通信，USB接口留给下载和串口监视器。
    Serial1.begin(STM32_UART_BAUD, SERIAL_8N1, STM32_RX_PIN, STM32_TX_PIN);
}

bool Stm32Link_ReadByte(uint8_t *value)
{
    if (value == nullptr || Serial1.available() == 0) return false;
    int received = Serial1.read();
    if (received < 0) return false;
    *value = (uint8_t)received;
    return true;
}

bool Stm32Link_SendByte(uint8_t value)
{
    if (Serial1.availableForWrite() < 1) return false;
    return Serial1.write(value) == 1;
}

bool Stm32Link_SendBytes(const uint8_t *data, uint8_t count)
{
    if (Serial1.availableForWrite() < count) return false;
    return Serial1.write(data, count) == count;
}
