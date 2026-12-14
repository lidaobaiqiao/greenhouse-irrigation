#include "GreenhouseNetwork.h"
#include "Config.h"
#include <WiFi.h>

bool Network_Init(void)
{
    WiFi.mode(WIFI_AP);
    IPAddress address(192, 168, 4, 1);
    IPAddress mask(255, 255, 255, 0);
    if (!WiFi.softAPConfig(address, address, mask)) return false;
    return WiFi.softAP(WIFI_AP_NAME, WIFI_AP_PASSWORD, 1, false, 4);
}

uint8_t Network_GetClientCount(void)
{
    return WiFi.softAPgetStationNum();
}
