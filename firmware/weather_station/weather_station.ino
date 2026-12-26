#include <ESP8266WiFi.h>
#include <WiFiClientSecure.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <Adafruit_BMP085.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ── Wi-Fi and MQTT Configuration ─────────────────────────────
const char* WIFI_SSID     = "YOUR_WIFI_NAME";
const char* WIFI_PASSWORD = "YOUR_WIFI_PASSWORD";
const char* MQTT_BROKER   = "YOUR_CLUSTER.s1.eu.hivemq.cloud";
const int   MQTT_PORT     = 8883;
const char* MQTT_USER     = "YOUR_MQTT_USERNAME";
const char* MQTT_PASS     = "YOUR_MQTT_PASSWORD";
const char* MQTT_CLIENT_ID = "ESP8266_WeatherStation_001";
const char* MQTT_TOPIC    = "weather/station";

// ── Pin Definitions ──────────────────────────────────────────
#define DHT_PIN    D5
#define DHT_TYPE   DHT22
#define LED_GREEN  D6
#define LED_YELLOW D7
#define LED_RED    D8

// ── Weather Thresholds ───────────────────────────────────────
const float TEMP_YELLOW_MIN   = 30.0f;
const float TEMP_RED_MIN       = 35.0f;
const float PRESSURE_LOW_MIN  = 980.0f;
const float PRESSURE_HIGH_MAX = 1040.0f;

const unsigned long SENSOR_INTERVAL_MS = 2500;
const unsigned long MQTT_RETRY_MS      = 5000;

// ── Objects ──────────────────────────────────────────────────
BearSSL::WiFiClientSecure wifiClient;
PubSubClient mqttClient(wifiClient);
DHT dht(DHT_PIN, DHT_TYPE);
Adafruit_BMP085 bmp;
LiquidCrystal_I2C lcd(0x27, 16, 2);

// ── Global State Variables ───────────────────────────────────
bool bmpAvailable    = false;
bool testMessageSent = false;
unsigned long lastSensorRead = 0;
unsigned long lastMQTTRetry  = 0;

// Global variables to store sensor data for the LCD
float g_temperature = 0.0f;
float g_humidity    = 0.0f;
float g_pressure    = 0.0f;

// ── Function Prototypes ──────────────────────────────────────
void connectWiFi();
void connectMQTT();
void readSensorsAndUpdateLEDs();
void updateLEDs(float temperature, float pressure);
void updateLCD();
void allLEDsOff();
void startupLEDTest();
void printMQTTStateExplanation(int state);

void setup() {
    Serial.begin(115200);
    delay(500);

    pinMode(LED_GREEN,  OUTPUT);
    pinMode(LED_YELLOW, OUTPUT);
    pinMode(LED_RED,    OUTPUT);
    allLEDsOff();
    startupLEDTest();

    dht.begin();
    
    if (bmp.begin()) {
        bmpAvailable = true;
        lcd.init();
        lcd.backlight();
lcd.setCursor(0,0);
lcd.print("Test LCD OK");
        lcd.backlight();
        lcd.setCursor(0, 0);
        lcd.print("Weather Station");
        lcd.setCursor(0, 1);
        lcd.print(" Initializing...");
        delay(1500);
        lcd.clear();
    } else {
        while (true) {
            digitalWrite(LED_RED, HIGH); delay(250);
            digitalWrite(LED_RED, LOW);  delay(250);
        }
    }

    wifiClient.setInsecure();
    wifiClient.setBufferSizes(512, 512);
    mqttClient.setServer(MQTT_BROKER, MQTT_PORT);
    mqttClient.setKeepAlive(60);
    mqttClient.setBufferSize(512);

    connectWiFi();
    connectMQTT();
}

void loop() {
    unsigned long now = millis();

    if (WiFi.status() != WL_CONNECTED) {
        connectWiFi();
    }

    if (!mqttClient.connected()) {
        if (now - lastMQTTRetry >= MQTT_RETRY_MS) {
            lastMQTTRetry = now;
            connectMQTT();
        }
    }

    mqttClient.loop();

    if (mqttClient.connected() && !testMessageSent) {
        String testPayload = "{\"status\":\"online\",\"device\":\"ESP8266\"}";
        if (mqttClient.publish(MQTT_TOPIC, testPayload.c_str())) {
            testMessageSent = true;
        }
    }

    if (now - lastSensorRead >= SENSOR_INTERVAL_MS) {
        lastSensorRead = now;
        readSensorsAndUpdateLEDs();
    }
}

void readSensorsAndUpdateLEDs() {
    g_humidity    = dht.readHumidity();
    g_temperature = dht.readTemperature();

    if (isnan(g_humidity) || isnan(g_temperature)) {
        Serial.println("[DHT22] Error reading sensor!");
        return;
    }

    g_pressure = bmp.readPressure() / 100.0f;

    Serial.print("Temp: "); Serial.print(g_temperature);
    Serial.print("C | Hum: "); Serial.print(g_humidity);
    Serial.print("% | Pres: "); Serial.println(g_pressure);

    updateLEDs(g_temperature, g_pressure);
    updateLCD(); 
}

void updateLEDs(float temperature, float pressure) {
    allLEDsOff();
    bool pressureExtreme = (pressure < PRESSURE_LOW_MIN || pressure > PRESSURE_HIGH_MAX);

    if (pressureExtreme || temperature > TEMP_RED_MIN) {
        digitalWrite(LED_RED, HIGH);
    } else if (temperature >= TEMP_YELLOW_MIN) {
        digitalWrite(LED_YELLOW, HIGH);
    } else {
        digitalWrite(LED_GREEN, HIGH);
    }
}

void updateLCD() {
    char tempStr[7];
    dtostrf(g_temperature, 5, 1, tempStr);

    lcd.setCursor(0, 0);
    lcd.print("T:");
    lcd.print(tempStr);
    lcd.print("C");
    
    lcd.setCursor(9, 0);
    lcd.print("H:");
    if ((int)g_humidity < 100) lcd.print(" ");
    if ((int)g_humidity < 10)  lcd.print(" ");
    lcd.print((int)g_humidity);
    lcd.print("%");

    char presStr[8];
    dtostrf(g_pressure, 6, 1, presStr);

    lcd.setCursor(0, 1);
    lcd.print("P:");
    lcd.print(presStr);
    lcd.print("hPa");

    lcd.setCursor(12, 1);
    bool pExtreme = (g_pressure < PRESSURE_LOW_MIN || g_pressure > PRESSURE_HIGH_MAX);

    if (pExtreme || g_temperature > TEMP_RED_MIN) {
        lcd.print("EXTR");
    } else if (g_temperature >= TEMP_YELLOW_MIN) {
        lcd.print("WARN");
    } else {
        lcd.print("NORM");
    }
}

void connectWiFi() {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    int attempts = 0;
    while (WiFi.status() != WL_CONNECTED && attempts < 20) {
        delay(500);
        attempts++;
    }
}

void connectMQTT() {
    if (WiFi.status() != WL_CONNECTED) return;
    if (mqttClient.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASS)) {
        Serial.println("[MQTT] Connected");
    } else {
        Serial.print("[MQTT] Failed, state: ");
        Serial.println(mqttClient.state());
    }
}

void allLEDsOff() {
    digitalWrite(LED_GREEN,  LOW);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED,    LOW);
}

void startupLEDTest() {
    digitalWrite(LED_GREEN,  HIGH); delay(200);
    digitalWrite(LED_GREEN,  LOW);
    digitalWrite(LED_YELLOW, HIGH); delay(200);
    digitalWrite(LED_YELLOW, LOW);
    digitalWrite(LED_RED,    HIGH); delay(200);
    digitalWrite(LED_RED,    LOW);
}
