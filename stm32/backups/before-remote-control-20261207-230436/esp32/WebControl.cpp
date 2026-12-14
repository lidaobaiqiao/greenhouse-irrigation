#include "WebControl.h"
#include "WebPage.h"
#include "Communication.h"
#include "GreenhouseNetwork.h"
#include <WebServer.h>

static WebServer Server(80);
static uint32_t RequestCount;
static String LastAction;

static void SendJson(int code, const String &body)
{
    Server.sendHeader("Cache-Control", "no-store");
    Server.send(code, "application/json; charset=utf-8", body);
}

static void HandleStatus(void)
{
    bool online = Communication_IsOnline();
    String json;
    json.reserve(256);
    json = "{\"online\":true,\"stm32Online\":";
    json += online ? "true" : "false";
    json += ",\"motorState\":" + String(online ? Communication_GetMotorState() : 255);
    json += ",\"steps\":" + String(Communication_GetMotorSteps());
    json += ",\"clients\":" + String(Network_GetClientCount());
    json += ",\"uptime\":" + String(millis() / 1000u);
    json += ",\"requestId\":" + String(RequestCount);
    json += ",\"lastAction\":\"" + LastAction + "\",\"executionEnabled\":false}";
    SendJson(200, json);
}

static void HandleAction(void)
{
    String action = Server.arg("action");
    if (action != "forward" && action != "reverse" && action != "pause" &&
        action != "resume" && action != "stop") {
        SendJson(400, "{\"received\":false,\"message\":\"不支持的操作\"}");
        return;
    }
    LastAction = action;
    RequestCount++;
    // 本阶段只接收手机操作，不转发动作给STM32，也不改变电机状态。
    String json = "{\"received\":true,\"executed\":false,\"action\":\"";
    json += action + "\",\"requestId\":" + String(RequestCount) + "}";
    SendJson(200, json);
    if (Serial) Serial.printf("WEB RECEIVED id=%lu action=%s (not executed)\n",
                              (unsigned long)RequestCount, action.c_str());
}

void WebControl_Init(void)
{
    RequestCount = 0;
    LastAction = "";
    Server.on("/", HTTP_GET, []() {
        Server.sendHeader("Cache-Control", "no-store");
        Server.send_P(200, "text/html; charset=utf-8", WEB_PAGE);
    });
    Server.on("/api/status", HTTP_GET, HandleStatus);
    Server.on("/api/action", HTTP_POST, HandleAction);
    Server.onNotFound([]() { SendJson(404, "{\"message\":\"未找到页面或接口\"}"); });
    Server.begin();
}

void WebControl_Task(void)
{
    Server.handleClient();
}
