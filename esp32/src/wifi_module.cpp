#include <Arduino.h>

#include "wifi_module.h"
#include "wifi_credentials.h"

bool wifiConnected = false;
int wifiErrorReason = 0;

TimerHandle_t wifiReconnectTimer;

void WiFiEvent(WiFiEvent_t event) {
    Serial.printf("[WIFI EVENT] event: %d\n", event);
    switch(event) {
        case SYSTEM_EVENT_STA_GOT_IP:
            wifiConnected = true;
            Serial.print("[WIFI TIMER] WiFi connected. IP address: ");
            Serial.println(WiFi.localIP());
            break;
        case SYSTEM_EVENT_STA_DISCONNECTED:
            wifiConnected = false;
            wifiErrorReason = (int) event;
            Serial.println("[WIFI TIMER] WiFi lost connection.");
            xTimerStart(wifiReconnectTimer, 0);
            break;
    }
}

void setupWifi() {
    WiFi.onEvent(WiFiEvent);

    wifiReconnectTimer = xTimerCreate("wifiTimer", pdMS_TO_TICKS(2000), pdTRUE, (void*)0, reinterpret_cast<TimerCallbackFunction_t>(connectToWifi));
    xTimerStart(wifiReconnectTimer, 0);
}

void connectToWifi() {
    if (!wifiConnected) {
        Serial.println("[WIFI TIMER] Connecting to WiFi...");
        WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
}