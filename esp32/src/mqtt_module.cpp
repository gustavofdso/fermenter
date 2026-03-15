#include <WiFi.h>

#include "mqtt_module.h"
#include "mqtt_credentials.h"

extern bool wifiConnected;

bool mqttConnected = false;
int mqttErrorReason = 0;

TimerHandle_t mqttReconnectTimer;

AsyncMqttClient mqttClient;

void onMqttConnect(bool sessionPresent) {
    mqttConnected = true;
    Serial.print("[MQTT TIMER] Connected to MQTT. Session present: ");
    Serial.println(sessionPresent);
}

void onMqttDisconnect(AsyncMqttClientDisconnectReason reason) {
    mqttConnected = false;
    mqttErrorReason = (int) reason;
    Serial.print("[MQTT TIMER] Disconnected from MQTT. Reason: ");
    Serial.println((int) reason);
    if (WiFi.isConnected()) {
        xTimerStart(mqttReconnectTimer, 0);
    }
}

void onMqttSubscribe(uint16_t packetId, uint8_t qos) {
    Serial.println("Subscribe acknowledged.");
    Serial.print("  packetId: ");
    Serial.println(packetId);
    Serial.print("  qos: ");
    Serial.println(qos);
}

void onMqttUnsubscribe(uint16_t packetId) {
    Serial.println("Unsubscribe acknowledged.");
    Serial.print("  packetId: ");
    Serial.println(packetId);
}

void onMqttMessage(char* topic, char* payload, AsyncMqttClientMessageProperties properties, size_t len, size_t index, size_t total) {
    Serial.println("Publish received.");
    Serial.print("  topic: ");
    Serial.println(topic);
    Serial.print("  qos: ");
    Serial.println(properties.qos);
    Serial.print("  dup: ");
    Serial.println(properties.dup);
    Serial.print("  retain: ");
    Serial.println(properties.retain);
    Serial.print("  len: ");
    Serial.println(len);
    Serial.print("  index: ");
    Serial.println(index);
    Serial.print("  total: ");
    Serial.println(total);
}

void onMqttPublish(uint16_t packetId) {
    Serial.println("Publish acknowledged.");
    Serial.print("  packetId: ");
    Serial.println(packetId);
}

void setupMqtt() {
    mqttClient.onConnect(onMqttConnect);
    mqttClient.onDisconnect(onMqttDisconnect);
    mqttClient.onSubscribe(onMqttSubscribe);
    mqttClient.onUnsubscribe(onMqttUnsubscribe);
    mqttClient.onMessage(onMqttMessage);
    mqttClient.onPublish(onMqttPublish);

    mqttClient.setServer(MQTT_HOST, MQTT_PORT);
    // mqttClient.setCredentials(MQTT_USER, MQTT_PASSWORD);

    mqttReconnectTimer = xTimerCreate("mqttTimer", pdMS_TO_TICKS(2000), pdTRUE, (void*)0, reinterpret_cast<TimerCallbackFunction_t>(connectToMqtt));
    xTimerStart(mqttReconnectTimer, 0);
}

void connectToMqtt() {
    if (!wifiConnected) {
        Serial.println("[MQTT TIMER] WiFi NOT connected. Waiting...");
    }
    else if (!mqttConnected) {
        Serial.println("[MQTT TIMER] WiFi OK. Connecting to MQTT...");
        mqttClient.connect();
    }
}