/**
 * ============================================================================
 * PROJECT: EcoSentinel-X / AirMatrix IoT (ESP32-S3 Firmware + Modular TFT UI)
 * DESCRIPTION: Multi-parameter environmental sensor node with Firestore REST 
 *              sync and live 1.8" ST7735 modular flicker-free dashboard UI.
 * ============================================================================
 */

#include <WiFi.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <WiFiClientSecure.h>
#include <DHT.h>
#include <Adafruit_INA219.h>
#include <Adafruit_AHTX0.h>
#include <Adafruit_BMP280.h>
#include <BH1750.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <time.h>
#include <math.h>

#include "Ui.h"  // Include modular UI definitions

// --- Configuration: Wi-Fi & Firebase ---
const char* WIFI_SSID = "IRON_MAN_2.4G";
const char* WIFI_PASSWORD = "'\"iloveyou3000\"'";

// Firestore REST API Configurations
const String PROJECT_ID = "studio-1142491547-98533";
const String API_KEY = "AIzaSyDTeORCY_Yglneqcwv2OObH3M9D-eR6qe4";
const String DEVICE_ID = "esp32S3_node_01";

// --- Sensor Pin Definitions ---
#define DHTPIN 4
#define DHTTYPE DHT11
#define MQ2_PIN 1
#define MQ7_PIN 2
#define DUST_PIN 3
#define DUST_LED_PIN 5
#define TP4056_CHRG_PIN 6

// --- I2C Bus Pins ---
#define I2C_SDA 8
#define I2C_SCL 9

// --- TFT Display Pin Definitions (Non-conflicting) ---
#define TFT_CS 10
#define TFT_RST 17
#define TFT_DC 18
#define TFT_LED 14  

// --- Initialization Objects ---
DHT dht(DHTPIN, DHTTYPE);
Adafruit_INA219 ina219;
Adafruit_AHTX0 aht;
Adafruit_BMP280 bmp;
BH1750 lightMeter;
Adafruit_ST7735 tft = Adafruit_ST7735(TFT_CS, TFT_DC, TFT_RST);

// --- Timing Intervals ---
unsigned long sampleIntervalMs = 10000;
unsigned long lastSampleTime = 0;

// --- Circular Buffer for Live 10-Sample TFT Graphs ---
const int BUFFER_SIZE = 10;
float historyAqi[BUFFER_SIZE] = { 45, 52, 68, 85, 74, 91, 110, 95, 82, 78 };
float historyTemp[BUFFER_SIZE] = { 26.5, 26.8, 27.2, 28.0, 28.5, 29.1, 29.6, 29.0, 28.2, 27.8 };
float historyMq2[BUFFER_SIZE] = { 30, 45, 60, 80, 50, 70, 95, 85, 60, 40 };
float historyPm25[BUFFER_SIZE] = { 20, 24, 31, 42, 38, 48, 58, 51, 41, 36 };
float historyBatt[BUFFER_SIZE] = { 90, 88, 85, 82, 80, 78, 75, 73, 70, 68 };

// --- Live Sensor Reading Globals for UI ---
float liveMq2 = 0.0;
float liveMq7 = 0.0;
float liveTemp = 25.0;
float liveHumi = 50.0;
float livePress = 1013.25;
float liveLux = 100.0;
int liveBattery = 100;

// NTP Time Servers for ISO Timestamps
const char* ntpServer = "pool.ntp.org";
const long gmtOffset_sec = 0;
const int daylightOffset_sec = 0;

// Returns 0.0 if the value is NaN or infinite
static inline double safeD(double v) {
  return isfinite(v) ? v : 0.0;
}

// Same for values that become integerValue (Firestore wants a string)
static inline String safeI(double v) {
  return String((long)(isfinite(v) ? v : 0.0));
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  // Pin Configurations
  pinMode(DUST_LED_PIN, OUTPUT);
  pinMode(TP4056_CHRG_PIN, INPUT_PULLUP);
  pinMode(TFT_LED, OUTPUT);
  analogWrite(TFT_LED, 200);

  // Initialize I2C Bus
  Wire.begin(I2C_SDA, I2C_SCL);

  // Initialize Display
  tft.initR(INITR_BLACKTAB);
  tft.setRotation(1);  // Landscape mode (160x128 pixels)

  // Draw Static UI Layout Once
  drawDashboardLayout(tft);

  // Initialize Sensors
  dht.begin();
  if (!ina219.begin()) Serial.println("WARNING: INA219 current sensor not found!");
  if (!aht.begin()) Serial.println("WARNING: AHT20 precision temp/humidity sensor not found!");
  if (!bmp.begin(0x77)) {
    Serial.println("WARNING: BMP280 pressure sensor not found!");
  } else {
    bmp.setSampling(Adafruit_BMP280::MODE_NORMAL, Adafruit_BMP280::SAMPLING_X2,
                    Adafruit_BMP280::SAMPLING_X16, Adafruit_BMP280::FILTER_X16, Adafruit_BMP280::STANDBY_MS_500);
  }
  if (!lightMeter.begin(BH1750::CONTINUOUS_HIGH_RES_MODE)) Serial.println("WARNING: BH1750 light sensor not found!");

  // Connect to Wi-Fi
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi Connected!");

  // Synchronize Time via NTP
  configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);

  // Initial partial render of data into layout
  refreshDashboardData(tft, historyAqi, historyTemp, liveMq2, liveMq7, liveTemp,
                       liveHumi, livePress, liveLux, liveBattery, BUFFER_SIZE);
}

void loop() {
  unsigned long currentMillis = millis();

  if (currentMillis - lastSampleTime >= sampleIntervalMs) {
    lastSampleTime = currentMillis;

    // Collects all sensor parameters and uploads full dataset to Firestore
    collectAndUploadTelemetry();

    // Partially refresh graphs and charts without wiping background borders
    refreshDashboardData(tft, historyAqi, historyTemp, liveMq2, liveMq7, liveTemp,
                         liveHumi, livePress, liveLux, liveBattery, BUFFER_SIZE);

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi Disconnected. Reconnecting...");
      WiFi.reconnect();
    }
  }
}

// --- Combined Sensor Collection & Firestore Upload ---
// --- Combined Sensor Collection & Firestore Upload ---
void collectAndUploadTelemetry() {
  // 1. Environmental Sensors
  float temperature = 25.0;
  float humidity = 50.0;
  sensors_event_t humidity_event, temp_event;
  if (aht.getEvent(&humidity_event, &temp_event)) {
    temperature = temp_event.temperature;
    humidity = humidity_event.relative_humidity;
  } else {
    temperature = dht.readTemperature();
    humidity = dht.readHumidity();
  }
  if (isnan(humidity) || isnan(temperature)) {
    temperature = 25.0;
    humidity = 50.0;
  }

  float pressure_hpa = bmp.readPressure() / 100.0;
  float ambient_lux = lightMeter.readLightLevel();

  // Gas Sensors
  int rawMq2 = analogRead(MQ2_PIN);
  float mq2_ppm = (rawMq2 / 4095.0) * 500.0;

  int rawMq7 = analogRead(MQ7_PIN);
  float mq7_ppm = (rawMq7 / 4095.0) * 100.0;

  // Dust Sensor
  digitalWrite(DUST_LED_PIN, LOW);
  delayMicroseconds(280);
  int rawDust = analogRead(DUST_PIN);
  delayMicroseconds(40);
  digitalWrite(DUST_LED_PIN, HIGH);

  float voltageDust = (rawDust / 4095.0) * 3.3;
  float dust_density = (voltageDust * 0.17) - 0.1;
  if (dust_density < 0) dust_density = 0.0;
  float pm25 = dust_density * 100.0;
  float pm10 = pm25 * 1.4;

  // Power Telemetry (INA219)
  float shuntvoltage = ina219.getShuntVoltage_mV();
  float busvoltage = ina219.getBusVoltage_V();
  float battery_voltage = busvoltage + (shuntvoltage / 1000.0);

  int battery_percent = (int)((battery_voltage - 3.0) / (4.2 - 3.0) * 100.0);
  if (battery_percent > 100) battery_percent = 100;
  if (battery_percent < 0) battery_percent = 0;

  bool charging = (digitalRead(TP4056_CHRG_PIN) == LOW);
  float boost_voltage = 5.03;

  // System Diagnostics
  int rssi = WiFi.RSSI();
  uint32_t free_heap = ESP.getFreeHeap();
  unsigned long uptime_s = millis() / 1000;
  int aqi = (int)(pm25 * 1.2);

  // Update Circular History Buffers for TFT Display UI
  updateCircularBuffer(historyAqi, aqi);
  updateCircularBuffer(historyTemp, temperature);
  updateCircularBuffer(historyMq2, mq2_ppm);
  updateCircularBuffer(historyPm25, pm25);
  updateCircularBuffer(historyBatt, battery_percent);

  // Get current UTC ISO timestamp via NTP
  struct tm timeinfo;
  char timeStringBuff[30];
  if (getLocalTime(&timeinfo)) {
    strftime(timeStringBuff, sizeof(timeStringBuff), "%Y-%m-%dT%H:%M:%SZ", &timeinfo);
  } else {
    strcpy(timeStringBuff, "2026-10-02T09:00:00Z");
  }

  // 2. Construct Firestore REST JSON Document with Expanded Memory Allocation
  StaticJsonDocument<2560> doc;  // Expanded from 1280 to 2560 bytes for all 19 fields
  JsonObject fields = doc.createNestedObject("fields");

  fields["deviceId"]["stringValue"] = DEVICE_ID;
  fields["timestamp"]["timestampValue"] = timeStringBuff;
  fields["temperature"]["doubleValue"] = safeD(temperature);
  fields["humidity"]["doubleValue"] = safeD(humidity);
  fields["barometric_pressure"]["doubleValue"] = safeD(pressure_hpa);
  fields["ambient_lux"]["doubleValue"] = safeD(ambient_lux);
  fields["mq2_ppm"]["doubleValue"] = safeD(mq2_ppm);
  fields["mq7_ppm"]["doubleValue"] = safeD(mq7_ppm);
  fields["pm25"]["doubleValue"] = safeD(pm25);
  fields["pm10"]["doubleValue"] = safeD(pm10);
  fields["dust_density"]["doubleValue"] = safeD(dust_density);
  fields["battery_voltage"]["doubleValue"] = safeD(battery_voltage);
  fields["battery_percent"]["integerValue"] = safeI(battery_percent);
  fields["boost_voltage"]["doubleValue"] = safeD(boost_voltage);
  fields["charging"]["booleanValue"] = charging;
  fields["rssi"]["integerValue"] = safeI(rssi);
  fields["free_heap"]["integerValue"] = safeI(free_heap);
  fields["uptime_s"]["integerValue"] = safeI(uptime_s);
  fields["aqi"]["integerValue"] = safeI(aqi);


  // Update Global UI Live Variables
  liveMq2 = mq2_ppm;
  liveMq7 = mq7_ppm;
  liveTemp = temperature;
  liveHumi = humidity;
  livePress = pressure_hpa;
  liveLux = ambient_lux;
  liveBattery = battery_percent;

  String jsonString;
  serializeJson(doc, jsonString);

  // 3. Send Secure HTTPS POST Request
  String url = "https://firestore.googleapis.com/v1/projects/" + PROJECT_ID + "/databases/(default)/documents/sensor_readings?key=" + API_KEY;

  WiFiClientSecure client;
  client.setInsecure();  // Bypasses TLS validation for secure HTTPS POST

  HTTPClient http;
  http.begin(client, url);
  http.addHeader("Content-Type", "application/json");

  int httpResponseCode = http.POST(jsonString);

  Serial.printf("JSON");
  Serial.println(jsonString);

  if (httpResponseCode > 0) {
    Serial.printf("Full Telemetry Upload Success! Code: %d\n", httpResponseCode);
  } else {
    Serial.printf("Error code: %s\n", http.errorToString(httpResponseCode).c_str());
  }
  http.end();
}

// --- Utility: Shift Buffer ---
void updateCircularBuffer(float* buffer, float newValue) {
  for (int i = 0; i < BUFFER_SIZE - 1; i++) {
    buffer[i] = buffer[i + 1];
  }
  buffer[BUFFER_SIZE - 1] = newValue;
}