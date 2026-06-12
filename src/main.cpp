#include <Arduino.h>
#include <esp_arduino_version.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include "secrets.h"

// WiFi virtual Wokwi
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASSWORD = "";

// Konfigurasi MQTT ThingsBoard Cloud
const char* MQTT_HOST = "thingsboard.cloud";
const int MQTT_PORT = 1883;
const char* TB_TOKEN = THINGSBOARD_TOKEN;
const char* TELEMETRY_TOPIC = "v1/devices/me/telemetry";
const char* DEVICE_NAME = "SmartVillage_Node1";

// Pin komponen virtual
const int DHT_PIN = 15;
const int SOIL_PIN = 34;
const int GREEN_LED_PIN = 25;
const int YELLOW_LED_PIN = 26;
const int RED_LED_PIN = 27;
const int PUMP_LED_PIN = 14;
const int BUZZER_PIN = 13;
const int BUZZER_FREQUENCY = 1200;
const int BUZZER_RESOLUTION = 8;

#if ESP_ARDUINO_VERSION_MAJOR < 3
const int BUZZER_CHANNEL = 0;
#endif

const int DHT_TYPE = DHT22;
const unsigned long SENSOR_INTERVAL_MS = 2000;
const unsigned long PUBLISH_INTERVAL_MS = 10000;
const unsigned long MQTT_RECONNECT_INTERVAL_MS = 5000;

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);

unsigned long lastSensorRead = 0;
unsigned long lastTelemetryPublish = 0;
unsigned long lastMqttReconnectAttempt = 0;

float temperature = 0.0;
float humidity = 0.0;
int soilMoisture = 0;
String soilStatus = "UNKNOWN";
bool pumpActive = false;
bool alertActive = false;
bool sensorDataReady = false;

void setupBuzzer() {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(BUZZER_PIN, BUZZER_FREQUENCY, BUZZER_RESOLUTION);
  ledcWriteTone(BUZZER_PIN, 0);
#else
  ledcSetup(BUZZER_CHANNEL, BUZZER_FREQUENCY, BUZZER_RESOLUTION);
  ledcAttachPin(BUZZER_PIN, BUZZER_CHANNEL);
  ledcWriteTone(BUZZER_CHANNEL, 0);
#endif
}

void setBuzzer(bool active) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWriteTone(BUZZER_PIN, active ? BUZZER_FREQUENCY : 0);
#else
  ledcWriteTone(BUZZER_CHANNEL, active ? BUZZER_FREQUENCY : 0);
#endif
}

bool isTokenPlaceholder() {
  return strcmp(TB_TOKEN, "GANTI_DENGAN_TOKEN_THINGSBOARD") == 0;
}

void connectWiFi() {
  if (WiFi.status() == WL_CONNECTED) {
    return;
  }

  Serial.print("[WiFi] Menghubungkan ke ");
  Serial.print(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("[WiFi] Terhubung");
  Serial.print("[WiFi] IP Address: ");
  Serial.println(WiFi.localIP());
}

bool connectMqtt() {
  if (mqttClient.connected()) {
    return true;
  }

  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("[MQTT] WiFi belum terhubung, koneksi MQTT ditunda");
    return false;
  }

  if (isTokenPlaceholder()) {
    Serial.println("[MQTT] TB_TOKEN masih placeholder. Ganti token agar koneksi ThingsBoard berhasil.");
    return false;
  }

  uint64_t chipId = ESP.getEfuseMac();
  String clientId = String(DEVICE_NAME) + "-" + String((uint32_t)(chipId & 0xFFFFFFFF), HEX);

  Serial.print("[MQTT] Menghubungkan ke ");
  Serial.print(MQTT_HOST);
  Serial.print(":");
  Serial.println(MQTT_PORT);

  bool connected = mqttClient.connect(clientId.c_str(), TB_TOKEN, nullptr);
  if (connected) {
    Serial.println("[MQTT] Terhubung ke ThingsBoard Cloud");
  } else {
    Serial.print("[MQTT] Gagal terhubung, state=");
    Serial.println(mqttClient.state());
  }

  return connected;
}

void updateSoilStatus() {
  if (soilMoisture < 30) {
    soilStatus = "DRY";
    pumpActive = true;
    alertActive = true;
  } else if (soilMoisture <= 50) {
    soilStatus = "WARNING";
    pumpActive = false;
    alertActive = false;
  } else {
    soilStatus = "NORMAL";
    pumpActive = false;
    alertActive = false;
  }
}

void updateActuators() {
  digitalWrite(GREEN_LED_PIN, soilStatus == "NORMAL" ? HIGH : LOW);
  digitalWrite(YELLOW_LED_PIN, soilStatus == "WARNING" ? HIGH : LOW);
  digitalWrite(RED_LED_PIN, soilStatus == "DRY" ? HIGH : LOW);
  digitalWrite(PUMP_LED_PIN, pumpActive ? HIGH : LOW);

  // Buzzer hanya aktif saat tanah kering agar alert lokal mudah terlihat saat demo.
  setBuzzer(alertActive);
}

bool readSensors() {
  float newTemperature = dht.readTemperature();
  float newHumidity = dht.readHumidity();

  if (isnan(newTemperature) || isnan(newHumidity)) {
    Serial.println("[Sensor] Gagal membaca DHT22. Cek koneksi diagram.");
    return false;
  }

  int rawSoil = analogRead(SOIL_PIN);

  // Potentiometer disimulasikan sebagai kelembaban tanah 0-100%.
  // Slider rendah = tanah kering, slider tinggi = tanah lembab.
  temperature = newTemperature;
  humidity = newHumidity;
  soilMoisture = constrain(map(rawSoil, 0, 4095, 0, 100), 0, 100);

  updateSoilStatus();
  updateActuators();
  sensorDataReady = true;

  return true;
}

void printTelemetryLog(const char* payload) {
  Serial.println();
  Serial.println("========== SMART VILLAGE TELEMETRY ==========");
  Serial.print("WiFi Status     : ");
  Serial.println(WiFi.status() == WL_CONNECTED ? "CONNECTED" : "DISCONNECTED");
  Serial.print("MQTT Status     : ");
  Serial.println(mqttClient.connected() ? "CONNECTED" : "DISCONNECTED");
  Serial.print("Temperature     : ");
  Serial.print(temperature, 1);
  Serial.println(" C");
  Serial.print("Humidity        : ");
  Serial.print(humidity, 1);
  Serial.println(" %");
  Serial.print("Soil Moisture   : ");
  Serial.print(soilMoisture);
  Serial.println(" %");
  Serial.print("Soil Status     : ");
  Serial.println(soilStatus);
  Serial.print("Pump Status     : ");
  Serial.println(pumpActive ? "ON" : "OFF");
  Serial.print("Alert Status    : ");
  Serial.println(alertActive ? "ACTIVE" : "INACTIVE");
  Serial.print("Payload JSON    : ");
  Serial.println(payload);
}

void publishTelemetry() {
  StaticJsonDocument<256> telemetry;
  telemetry["temperature"] = round(temperature * 10.0) / 10.0;
  telemetry["humidity"] = round(humidity * 10.0) / 10.0;
  telemetry["soil_moisture"] = soilMoisture;
  telemetry["soil_status"] = soilStatus;
  telemetry["pump_status"] = pumpActive ? "ON" : "OFF";
  telemetry["alert_status"] = alertActive;
  telemetry["device"] = DEVICE_NAME;

  char payload[256];
  serializeJson(telemetry, payload);

  printTelemetryLog(payload);

  if (!mqttClient.connected()) {
    Serial.println("[Publish] GAGAL - MQTT belum terhubung");
    Serial.println("==============================================");
    return;
  }

  bool published = mqttClient.publish(TELEMETRY_TOPIC, payload);
  Serial.print("[Publish] ");
  Serial.println(published ? "BERHASIL terkirim ke ThingsBoard" : "GAGAL publish ke ThingsBoard");
  Serial.println("==============================================");
}

void setup() {
  Serial.begin(115200);
  delay(500);

  Serial.println();
  Serial.println("Smart Village Agriculture - ESP32 Wokwi");
  Serial.println("Monitoring sensor dan irigasi otomatis virtual");

  pinMode(GREEN_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(PUMP_LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(SOIL_PIN, INPUT);

  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(YELLOW_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(PUMP_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  setupBuzzer();

  analogReadResolution(12);
  analogSetPinAttenuation(SOIL_PIN, ADC_11db);

  dht.begin();
  connectWiFi();

  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
}

void loop() {
  unsigned long now = millis();

  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }

  if (mqttClient.connected()) {
    mqttClient.loop();
  } else if (lastMqttReconnectAttempt == 0 || now - lastMqttReconnectAttempt >= MQTT_RECONNECT_INTERVAL_MS) {
    lastMqttReconnectAttempt = now;
    connectMqtt();
  }

  if (!sensorDataReady || now - lastSensorRead >= SENSOR_INTERVAL_MS) {
    lastSensorRead = now;
    readSensors();
  }

  if (sensorDataReady && (lastTelemetryPublish == 0 || now - lastTelemetryPublish >= PUBLISH_INTERVAL_MS)) {
    lastTelemetryPublish = now;
    publishTelemetry();
  }
}
