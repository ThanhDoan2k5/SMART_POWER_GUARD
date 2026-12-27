#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "secrets.h"

#ifdef BOARD_ESP32_REGULAR
  #include <Wire.h>
  #include <Adafruit_AHTX0.h>
  #include <PZEM004Tv30.h>
#else
  #include <DHT.h>
#endif

// ===================== CAU HINH MQTT =====================
const char* MQTT_BROKER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
const char* TOPIC_BASE  = "spg/thanhdoan2k5";

// ===================== CAU HINH CHAN GPIO =====================
#ifdef BOARD_ESP32_REGULAR
  // Module Relay 1 kenh bo do: kich muc CAO (HIGH = BAT, LOW = TAT)
  constexpr bool RELAY_ACTIVE_LOW = false;
  const uint8_t RELAY_PINS[4] = {25, 26, 27, 32};

  // Cam bien nhiet do/do am AHT20 (I2C)
  constexpr int I2C_SDA_PIN = 22;
  constexpr int I2C_SCL_PIN = 21;
  Adafruit_AHTX0 aht;
  bool ahtOk = false;

  // Nut nhan vat ly dieu khien Relay 1 (noi GND, dung tro keo len noi bo)
  constexpr uint8_t BTN_PIN_1 = 14;

  // Cam bien do dien nang PZEM-004T V3.0 (UART2: dau cheo TX->RX2, RX->TX2)
  constexpr int PZEM_RX_PIN = 34; // Noi vao chan TX cua PZEM
  constexpr int PZEM_TX_PIN = 16; // Noi vao chan RX cua PZEM
  PZEM004Tv30 pzem(Serial2, PZEM_RX_PIN, PZEM_TX_PIN);
#else
  // ESP32-S3: Module Relay 4 kenh kich muc THAP (LOW = BAT, HIGH = TAT)
  constexpr bool RELAY_ACTIVE_LOW = true;
  // Bo duc lo test: 1-2-3-4 tuong duong GPIO 18, 3, 9, 10
  const uint8_t RELAY_PINS[4] = {18, 3, 9, 10};
  // Mach in PCB:
  // const uint8_t RELAY_PINS[4] = {4, 5, 6, 7};

  // Cam bien nhiet do/do am DHT11
  constexpr uint8_t DHT_PIN = 5;
  #define DHT_TYPE DHT11
  DHT dht(DHT_PIN, DHT_TYPE);

  // 4 nut nhan vat ly (mac dinh keo len noi bo INPUT_PULLUP)
  const uint8_t BTN_PINS[4] = {1, 2, 42, 41};
#endif

// ===================== BIEN TRANG THAI =====================
WiFiClient espClient;
PubSubClient mqtt(espClient);

bool relayState[4] = {false, false, false, false};

float lastVoltV  = 0.0f;
float lastCurrA  = 0.0f;
float lastPowerW = 0.0f;
float lastEnergy = 0.0f;
float lastTempC  = 0.0f;
float lastHumPct = 0.0f;

unsigned long lastEnvReadMs  = 0;
unsigned long lastPzemReadMs = 0;

#ifdef BOARD_ESP32_REGULAR
bool lastBtn1Reading = HIGH;
bool btn1StableState = HIGH;
unsigned long lastBtn1DebounceMs = 0;
const unsigned long DEBOUNCE_MS = 40;
#else
bool lastBtnReading[4] = {HIGH, HIGH, HIGH, HIGH};
bool btnStableState[4] = {HIGH, HIGH, HIGH, HIGH};
unsigned long lastDebounceMs[4] = {0, 0, 0, 0};
const unsigned long DEBOUNCE_MS = 40;
#endif

float maxPowerW = 1500.0f;
bool overloadFlag = false;

unsigned long lastStatePubMs = 0;
unsigned long lastReconnectMs = 0;

void applyRelay(uint8_t idx, bool on) {
  relayState[idx] = on;
  uint8_t pin = RELAY_PINS[idx];
  if (RELAY_ACTIVE_LOW) {
    if (on) {
      pinMode(pin, OUTPUT);
      digitalWrite(pin, LOW);
    } else {
      pinMode(pin, INPUT);
    }
  } else {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, on ? HIGH : LOW);
  }
  Serial.printf("[RELAY] Kenh %u (GPIO%u) -> %s\n", idx + 1, pin, on ? "ON" : "OFF");
}

void publishState() {
  if (!mqtt.connected()) return;

  JsonDocument doc;
  doc["r1"] = relayState[0] ? 1 : 0;
  doc["r2"] = relayState[1] ? 1 : 0;
  doc["r3"] = relayState[2] ? 1 : 0;
  doc["r4"] = relayState[3] ? 1 : 0;
  doc["v"] = lastVoltV;
  doc["i"] = lastCurrA;
  doc["p"] = lastPowerW;
  doc["e"] = lastEnergy;
  doc["t"] = lastTempC;
  doc["h"] = lastHumPct;
  doc["overload"] = overloadFlag;

  char buf[300];
  serializeJson(doc, buf);
  String topic = String(TOPIC_BASE) + "/state";
  mqtt.publish(topic.c_str(), buf, true);
}

void readEnvSensor() {
  unsigned long now = millis();
  if (now - lastEnvReadMs < 2500) return;
  lastEnvReadMs = now;

#ifdef BOARD_ESP32_REGULAR
  if (!ahtOk) {
    ahtOk = aht.begin();
    if (!ahtOk) {
      Serial.println("[AHT20] NOT FOUND! Kiem tra day SDA=22, SCL=21, 3V3, GND");
      return;
    }
    Serial.println("[AHT20] OK");
  }
  sensors_event_t humidity, temp;
  if (aht.getEvent(&humidity, &temp)) {
    lastTempC = temp.temperature;
    lastHumPct = humidity.relative_humidity;
    Serial.printf("[AHT20] Temp: %.1f C | Hum: %.1f %%\n", lastTempC, lastHumPct);
  }
#else
  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t)) lastTempC = t;
  if (!isnan(h)) lastHumPct = h;
#endif
}

void readPzemSensor() {
#ifdef BOARD_ESP32_REGULAR
  unsigned long now = millis();
  unsigned long interval = (lastVoltV > 0.0f) ? 2000UL : 5000UL;
  if (now - lastPzemReadMs < interval) return;
  lastPzemReadMs = now;

  float v = pzem.voltage();
  if (isnan(v)) {
    lastVoltV = 0.0f;
    lastCurrA = 0.0f;
    lastPowerW = 0.0f;
    lastEnergy = 0.0f;
    return;
  }

  float i = pzem.current();
  float p = pzem.power();
  float e = pzem.energy();

  lastVoltV  = v;
  lastCurrA  = isnan(i) ? 0.0f : i;
  lastPowerW = isnan(p) ? 0.0f : p;
  lastEnergy = isnan(e) ? 0.0f : e;

  Serial.printf("[PZEM] V=%.1fV | I=%.2fA | P=%.1fW | E=%.3fkWh\n",
                lastVoltV, lastCurrA, lastPowerW, lastEnergy);

  // Tu dong ngat bao ve qua tai
  if (lastPowerW > maxPowerW) {
    if (!overloadFlag) {
      overloadFlag = true;
      Serial.printf("[PROTECT] QUA TAI! %.1fW > %.1fW -> Ngat tat ca Relay!\n",
                    lastPowerW, maxPowerW);
      for (uint8_t k = 0; k < 4; k++) applyRelay(k, false);
      publishState();
    }
  }
#endif
}

void onMqttMessage(char* topic, byte* payload, unsigned int length) {
  String t = String(topic);
  String msg;
  msg.reserve(length);
  for (unsigned int i = 0; i < length; i++) {
    msg += (char)payload[i];
  }
  msg.trim();
  msg.toUpperCase();

  Serial.printf("[MQTT] %s -> %s\n", t.c_str(), msg.c_str());

  String prefix = String(TOPIC_BASE) + "/relay/";
  if (t.startsWith(prefix) && t.endsWith("/set")) {
    String ch = t.substring(prefix.length(), t.length() - 4);
    bool on = (msg == "ON" || msg == "1" || msg == "TRUE");
    if (on && overloadFlag) {
      overloadFlag = false;
    }
    if (ch == "all") {
      for (uint8_t i = 0; i < 4; i++) applyRelay(i, on);
    } else {
      int idx = ch.toInt() - 1;
      if (idx >= 0 && idx < 4) applyRelay(idx, on);
    }
    publishState();
    return;
  }

  if (t == String(TOPIC_BASE) + "/config/max_power") {
    float v = msg.toFloat();
    if (v >= 5.0f && v <= 5000.0f) {
      maxPowerW = v;
      Serial.printf("[CFG] maxPowerW = %.1f W\n", maxPowerW);
    }
  }
}

void handleButtons() {
  unsigned long now = millis();
#ifdef BOARD_ESP32_REGULAR
  bool reading = digitalRead(BTN_PIN_1);
  if (reading != lastBtn1Reading) {
    lastBtn1DebounceMs = now;
    lastBtn1Reading = reading;
  }
  if ((now - lastBtn1DebounceMs) > DEBOUNCE_MS) {
    if (reading != btn1StableState) {
      btn1StableState = reading;
      if (btn1StableState == LOW) {
        bool nextState = !relayState[0];
        if (nextState && overloadFlag) overloadFlag = false;
        applyRelay(0, nextState);
        Serial.printf("[BTN] Nut nhan (GPIO%u) -> Relay 1 -> %s\n",
                      BTN_PIN_1, relayState[0] ? "ON" : "OFF");
        publishState();
      }
    }
  }
#else
  for (uint8_t i = 0; i < 4; i++) {
    bool reading = digitalRead(BTN_PINS[i]);
    if (reading != lastBtnReading[i]) {
      lastDebounceMs[i] = now;
      lastBtnReading[i] = reading;
    }
    if ((now - lastDebounceMs[i]) > DEBOUNCE_MS) {
      if (reading != btnStableState[i]) {
        btnStableState[i] = reading;
        if (btnStableState[i] == LOW) {
          applyRelay(i, !relayState[i]);
          Serial.printf("[BTN] Toggle Relay %d -> %s\n", i + 1, relayState[i] ? "ON" : "OFF");
          publishState();
        }
      }
    }
  }
#endif
}

void ensureMqttConnected() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  unsigned long now = millis();
  if (now - lastReconnectMs < 3000) return;
  lastReconnectMs = now;

#ifdef BOARD_ESP32_REGULAR
  String clientId = "SPG-ESP32-" + String((uint32_t)ESP.getEfuseMac(), HEX);
#else
  String clientId = "SPG-ESP32S3-" + String((uint32_t)ESP.getEfuseMac(), HEX);
#endif
  String statusTopic = String(TOPIC_BASE) + "/status";
  Serial.print("[MQTT] Connecting... ");
  if (mqtt.connect(clientId.c_str(), statusTopic.c_str(), 1, true, "offline")) {
    Serial.println("OK");
    mqtt.publish(statusTopic.c_str(), "online", true);
    mqtt.subscribe((String(TOPIC_BASE) + "/relay/+/set").c_str());
    mqtt.subscribe((String(TOPIC_BASE) + "/config/max_power").c_str());
    publishState();
  } else {
    Serial.printf("FAIL (rc=%d)\n", mqtt.state());
  }
}

void setup() {
  Serial.begin(115200);
  delay(300);

  for (uint8_t i = 0; i < 4; i++) {
    applyRelay(i, false);
#ifndef BOARD_ESP32_REGULAR
    pinMode(BTN_PINS[i], INPUT_PULLUP);
#endif
  }

#ifdef BOARD_ESP32_REGULAR
  pinMode(BTN_PIN_1, INPUT_PULLUP);
  Serial.println("\n[BOOT] SMART POWER GUARD - ESP32");
  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  ahtOk = aht.begin();
  if (ahtOk) {
    Serial.println("[AHT20] OK");
  } else {
    Serial.println("[AHT20] NOT FOUND! Kiem tra day SDA=22, SCL=21, 3V3, GND");
  }
#else
  dht.begin();
#endif

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("[WiFi] Connecting to %s\n", WIFI_SSID);

  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(onMqttMessage);
  mqtt.setBufferSize(512);
}

void loop() {
  handleButtons();
  readEnvSensor();
  readPzemSensor();
  ensureMqttConnected();
  mqtt.loop();

  unsigned long now = millis();
  if (now - lastStatePubMs >= 2000) {
    lastStatePubMs = now;
    publishState();
  }
}
