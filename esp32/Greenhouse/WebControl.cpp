#include "WebControl.h"
#include "WebPage.h"
#include "Communication.h"
#include "GreenhouseNetwork.h"
#include <WebServer.h>
#include "LinkProtocol.h"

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
    json.reserve(384);
    json = "{\"online\":true,\"stm32Online\":";
    json += online ? "true" : "false";
    json += ",\"motorState\":" + String(online ? Communication_GetMotorState() : 255);
    json += ",\"steps\":" + String(Communication_GetMotorSteps());
    json += ",\"clients\":" + String(Network_GetClientCount());
    json += ",\"uptime\":" + String(millis() / 1000u);
    json += ",\"requestId\":" + String(RequestCount);
    json += ",\"lastAction\":\"" + LastAction + "\",\"executionEnabled\":true";
    json += ",\"canControl\":" + String(Communication_CanControl() ? "true" : "false");
    json += ",\"commandId\":" + String(Communication_GetCommandId());
    json += ",\"commandState\":" + String(Communication_GetCommandState());
    json += ",\"commandResult\":" + String(Communication_GetCommandResult()) + "}";
    SendJson(200, json);
}

static void HandleAction(void)
{
    String action = Server.arg("action");
    uint8_t code = action == "forward" ? ACTION_FORWARD :
                   action == "reverse" ? ACTION_REVERSE :
                   action == "pause" ? ACTION_PAUSE :
                   action == "resume" ? ACTION_RESUME :
                   action == "stop" ? ACTION_STOP : 0;
    uint8_t result;
    if (Server.arg("controlVersion") != "2") {
        SendJson(409, "{\"received\":false,\"message\":\"请刷新页面后再操作\"}");
        return;
    }
    if (code == 0) {
        SendJson(400, "{\"received\":false,\"message\":\"不支持的操作\"}");
        return;
    }
    result = Communication_RequestAction(code, RequestCount + 1u);
    if (result != RESULT_OK) {
        SendJson(409, result == RESULT_BUSY ?
                 "{\"received\":false,\"message\":\"上一操作仍在等待确认，可先停止\"}" :
                 "{\"received\":false,\"message\":\"STM32尚未连接，请稍后再试\"}");
        return;
    }
    LastAction = action;
    RequestCount++;
    String json = "{\"received\":true,\"stm32Confirmed\":false,\"action\":\"";
    json += action + "\",\"requestId\":" + String(RequestCount) + "}";
    SendJson(202, json);
    if (Serial) Serial.printf("WEB CONTROL id=%lu action=%s queued\n", (unsigned long)RequestCount, action.c_str());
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
