#include "Esp32Link.h"

/* USART3: PB10发送到ESP32 GPIO5，PB11接收ESP32 GPIO6。 */
#define ESP32_BAUD 115200u
#define RX_BUFFER_SIZE 128u

static uint8_t RxBuffer[RX_BUFFER_SIZE];
static volatile uint8_t RxHead;
static volatile uint8_t RxTail;
static volatile uint8_t RxError;
static uint8_t TxBuffer[128];
static volatile uint8_t TxHead;
static volatile uint8_t TxTail;

void Esp32Link_Init(void)
{
    GPIO_InitTypeDef gpio;
    USART_InitTypeDef uart;
    NVIC_InitTypeDef interrupt;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE);

    gpio.GPIO_Pin = GPIO_Pin_10;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &gpio);
    gpio.GPIO_Pin = GPIO_Pin_11;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &gpio);

    USART_StructInit(&uart);
    uart.USART_BaudRate = ESP32_BAUD;
    uart.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;
    USART_Init(USART3, &uart); /* 8位数据、无校验、1位停止位。 */
    RxHead = 0;
    RxTail = 0;
    RxError = 0;
    TxHead = 0;
    TxTail = 0;

    interrupt.NVIC_IRQChannel = USART3_IRQn;
    interrupt.NVIC_IRQChannelPreemptionPriority = 1;
    interrupt.NVIC_IRQChannelSubPriority = 0;
    interrupt.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&interrupt);
    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
    USART_Cmd(USART3, ENABLE);
}

uint8_t Esp32Link_ReadByte(uint8_t *value)
{
    if (value == 0 || RxHead == RxTail) return 0;
    *value = RxBuffer[RxTail];
    RxTail = (uint8_t)((RxTail + 1u) & (RX_BUFFER_SIZE - 1u));
    return 1;
}

uint8_t Esp32Link_SendBytes(const uint8_t *data, uint8_t count)
{
    uint8_t i;
    uint8_t head = TxHead;
    uint8_t free = (uint8_t)((TxTail - head - 1u) & 127u);
    if (count > free) return 0;
    for (i = 0; i < count; i++) {
        TxBuffer[head] = data[i];
        head = (uint8_t)((head + 1u) & 127u);
    }
    /* 发布整帧后再使能发送中断，避免主循环等待串口。 */
    TxHead = head;
    USART_ITConfig(USART3, USART_IT_TXE, ENABLE);
    return 1;
}

uint8_t Esp32Link_SendByte(uint8_t value)
{
    return Esp32Link_SendBytes(&value, 1);
}

void Esp32Link_DiscardRx(void)
{
    RxTail = RxHead;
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
void USART3_IRQHandler(void)
{
    uint16_t status = USART3->SR;
    uint8_t value;
    uint8_t next;

    if (status & (USART_SR_RXNE | USART_SR_ORE | USART_SR_FE |
                  USART_SR_NE | USART_SR_PE)) {
        value = (uint8_t)USART3->DR;
        if (status & (USART_SR_ORE | USART_SR_FE | USART_SR_NE | USART_SR_PE)) {
            RxError = 1;
        } else {
            next = (uint8_t)((RxHead + 1u) & (RX_BUFFER_SIZE - 1u));
            if (next == RxTail) RxError = 1;
            else { RxBuffer[RxHead] = value; RxHead = next; }
        }
    }
    if ((status & USART_SR_TXE) && (USART3->CR1 & USART_CR1_TXEIE)) {
        if (TxTail != TxHead) {
            USART_SendData(USART3, TxBuffer[TxTail]);
            TxTail = (uint8_t)((TxTail + 1u) & 127u);
        } else USART_ITConfig(USART3, USART_IT_TXE, DISABLE);
    }
}
