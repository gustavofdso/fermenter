// Wireless libraries
#include "wifi_module.h"
#include "mqtt_module.h"

extern bool wifiConnected;
extern int wifiErrorReason;

extern bool mqttConnected;
extern int mqttErrorReason;

extern AsyncMqttClient mqttClient;

// Peripheral libraries
#include "DHT.h"
#include "HX711.h"
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// Global variables
#define DHTTYPE DHT11
#define DHTPIN 13

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1

#define LOADCELL_DOUT_PIN 12
#define LOADCELL_SCK_PIN 14

const float LOADCELL_OFFSET = 1780000.0;
const float LOADCELL_DIVIDER = -11.0;

#define BUBBLE_PIN 27
#define BUBBLE_LED_PIN 18

#define TEMP_BUTTON_PIN 23
#define TEMP_LED_PIN 17

// Peripheral definition

DHT dht(DHTPIN, DHTTYPE);

HX711 scale;

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Local variables
float temperature = 0;
float weight = 0;

volatile bool bubbleTriggered = false;
volatile bool tempButtonTriggered = false;

unsigned long lastTempSent = 0;

// Functions
void IRAM_ATTR onBubbleInterrupt() {
    bubbleTriggered = true;
}

void IRAM_ATTR onTempInterrupt() {
    tempButtonTriggered = true;
}

void updateDisplay() {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.setTextColor(SH110X_WHITE);
    display.setTextSize(1);

    display.print("WiFi:");
    if (wifiConnected) {
        display.print("OK ");
        display.println(WiFi.localIP());
    } else {
        display.print("ERR ");
        display.println(wifiErrorReason);
    }
    display.print("MQTT:");
    if (mqttConnected) {
        display.println("OK ");
    } else {
        display.print("ERR ");
        display.println(mqttErrorReason);
    }

    display.print("Temp: ");
    display.println(temperature);
    display.print("Weight: ");
    display.println(weight);
    
    display.display();
}

void setup() {
    Serial.begin(115200);
    Serial.println();
    Serial.println();
    
    // Wireless setup
    setupWifi();
    setupMqtt();

    // Peripheral setup
    if(!display.begin(0x3C, true)) {
        Serial.println(F("Display allocation failed!"));
        for(;;);
    }
    delay(2000);

    dht.begin();

    scale.begin(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN);

    // // Scale test
    // while (true) {
    //     Serial.print("Read: ");
    //     Serial.println(scale.read_average(30));
    //     delay(100);
    // }

    // // Scale calibration
    // Serial.println("Tare: Remove any weight from the scale.");
    // delay(5000);
    // Serial.print("Offset: ");
    // Serial.println(scale.read_average(30));

    // Serial.println("Calibration: Place known weight on the scale.");
    // delay(5000);
    // Serial.print("Read average: ");
    // Serial.println(scale.read_average(30));
    // delay(5000);

    scale.set_offset(LOADCELL_OFFSET);
    scale.set_scale(LOADCELL_DIVIDER); // Read average / Known weight

    pinMode(BUBBLE_PIN, INPUT_PULLUP);
    pinMode(BUBBLE_LED_PIN, OUTPUT);

    pinMode(TEMP_BUTTON_PIN, INPUT_PULLUP);
    pinMode(TEMP_LED_PIN, OUTPUT);

    attachInterrupt(digitalPinToInterrupt(BUBBLE_PIN), onBubbleInterrupt, RISING);
    attachInterrupt(digitalPinToInterrupt(TEMP_BUTTON_PIN), onTempInterrupt, FALLING);
}

void loop() {
    if (bubbleTriggered) {
        digitalWrite(BUBBLE_LED_PIN, HIGH);
        mqttClient.publish("esp32/bubble", 2, true, "1");
        digitalWrite(BUBBLE_LED_PIN, LOW);

        bubbleTriggered = false;
    }

    unsigned long now = millis();
    if (tempButtonTriggered or (now - lastTempSent >= 60*1000)) {
        temperature = dht.readTemperature();
        weight = scale.get_units(30);

        digitalWrite(TEMP_LED_PIN, HIGH);
        mqttClient.publish("esp32/temperature", 1, true, String(temperature).c_str());
        mqttClient.publish("esp32/weight", 1, true, String(weight).c_str());
        digitalWrite(TEMP_LED_PIN, LOW);

        tempButtonTriggered = false;
        lastTempSent = now;
    }

    updateDisplay();
    delay(1000);
}