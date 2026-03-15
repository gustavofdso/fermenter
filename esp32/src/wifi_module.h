#ifndef WIFI_MODULE_H
#define WIFI_MODULE_H

#include <WiFi.h>

extern bool wifiConnected;
extern int wifiErrorReason;

extern TimerHandle_t wifiReconnectTimer;

void setupWifi();
void connectToWifi();

#endif