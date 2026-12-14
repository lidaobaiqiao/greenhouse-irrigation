#include "Esp32Link.h"

/* USART2: PA2发送到ESP32 GPIO5，PA3接收ESP32 GPIO6。 */
#define ESP32_BAUD 115200u
#define RX_BUFFER_SIZE 128u

static uint8_t RxBuffer[RX_BUFFER_SIZE];
static volatile uint8_t RxHead;
static volatile uint8_t RxTail;
static volatile uint8_t RxError;

void Esp32Link_Init(void)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef uart;
    NVIC_InitTypeDef interrupt;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);

    gpio.GPIO_Pin = GPIO_Pin_2;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &gpio);
    gpio.GPIO_Pin = GPIO_Pin_3;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &gpio);

    USART_StructInit(&uart);
    uart.USART_BaudRate = ESP32_BAUD;
    uart.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART2, &uart); /* 8位数据、无校验、1位停止位。 */
    RxHead = 0;
    RxTail = 0;
    RxError = 0;

    interrupt.NVIC_IRQChannel = USART2_IRQn;
    interrupt.NVIC_IRQChannelPreemptionPriority = 1;
    interrupt.NVIC_IRQChannelSubPriority = 0;
    interrupt.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&interrupt);
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART2, ENABLE);
}

uint8_t Esp32Link_ReadByte(uint8_t *value)
{
    if (value == 0 || RxHead == RxTail) return 0;
    *value = RxBuffer[RxTail];
    RxTail = (uint8_t)((RxTail + 1u) & (RX_BUFFER_SIZE - 1u));
    return 1;
}

uint8_t Esp32Link_SendByte(uint8_t value)
{
    if (USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET) return 0;
    USART_SendData(USART2, value);
    return 1;
}

uint8_t Esp32Link_TakeRxError(void)
{
    uint8_t error;
    uint32_t interrupt_mask = __get_PRIMASK();

    __disable_irq();
    error = RxError;
    RxError = 0;
    __set_PRIMASK(interrupt_mask);
    return error;
}

/* 中断只收字节，不解析命令，也不驱动电机。 */
void USART2_IRQHandler(void)
{
    uint16_t status = USART2->SR;
    uint8_t value;
    uint8_t next;

    if ((status & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE |
                   USART_SR_NE | USART_SR_PE)) == 0) return;
    value = (uint8_t)USART2->DR; /* 先读SR再读DR，清接收和错误标志。 */
    if (status & (USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE))
    {
        RxError = 1;
        return;
    }
    next = (uint8_t)((RxHead + 1u) & (RX_BUFFER_SIZE - 1u));
    if (next == RxTail)
    {
        RxError = 1;
        return;
    }
    RxBuffer[RxHead] = value;
    RxHead = next;
}
