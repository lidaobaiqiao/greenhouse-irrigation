#include "GreenhouseNetwork.h"
#include "Config.h"
#include <WiFi.h>
#include <esp_wifi.h>

bool Network_Init(void)
{
    if (!WiFi.mode(WIFI_AP)) return false;
    // 部分C3 SuperMini在默认高发射功率下热点不可见，先限制到8.5dBm。
    if (!WiFi.setTxPower(WIFI_POWER_8_5dBm)) return false;
    IPAddress address(192, 168, 4, 1);
    IPAddress mask(255, 255, 255, 0);
    if (!WiFi.softAPConfig(address, address, mask)) return false;
    return WiFi.softAP(WIFI_AP_NAME, WIFI_AP_PASSWORD, 1, false, 4);
}

void Network_PrintStatus(void)
{
    wifi_config_t config = {};
    int8_t power = 0;
    esp_err_t configResult = esp_wifi_get_config(WIFI_IF_AP, &config);
    esp_err_t powerResult = esp_wifi_get_max_tx_power(&power);
    if (configResult == ESP_OK) {
        Serial.printf("AP actual ssid=%.*s channel=%u hidden=%u mac=%s clients=%u\n",
                      (int)config.ap.ssid_len, (const char *)config.ap.ssid,
                      config.ap.channel, config.ap.ssid_hidden,
                      WiFi.softAPmacAddress().c_str(), Network_GetClientCount());
    } else Serial.printf("AP config read error=%d\n", (int)configResult);
    if (powerResult == ESP_OK) Serial.printf("AP tx_power=%.2f dBm\n", power / 4.0);
    else Serial.printf("AP power read error=%d\n", (int)powerResult);
}

uint8_t Network_GetClientCount(void)
{
    return WiFi.softAPgetStationNum();
}
