#ifndef GREENHOUSE_NETWORK_H
#define GREENHOUSE_NETWORK_H

#include <Arduino.h>
bool Network_Init(void);
uint8_t Network_GetClientCount(void);
void Network_PrintStatus(void);

#endif
