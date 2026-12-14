#ifndef GREENHOUSE_CONFIG_H
#define GREENHOUSE_CONFIG_H

// STM32 PB10(TX) -> ESP32 GPIO5(RX)。
// STM32 PB11(RX) <- ESP32 GPIO6(TX)，两块板GND共地。
#define STM32_RX_PIN 5
#define STM32_TX_PIN 6
#define STM32_UART_BAUD 115200UL

// 手机直连热点；热点本身不提供互联网。
#define WIFI_AP_NAME "Greenhouse"
#define WIFI_AP_PASSWORD "Greenhouse123"

#endif
