#ifndef MQTT_MODULE_H
#define MQTT_MODULE_H

#include <AsyncMqttClient.h>

extern bool mqttConnected;
extern int mqttErrorReason;

extern TimerHandle_t mqttReconnectTimer;

extern AsyncMqttClient mqttClient;

void setupMqtt();
void connectToMqtt();

#endif