#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include <DHT.h>
#include "secrets.h"

// ===================== CAU HINH MQTT =====================
const char* MQTT_BROKER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
const char* TOPIC_BASE  = "spg/thanhdoan2k5";

// ===================== CAU HINH CHAN GPIO =====================
// Module Relay 4 kenh Songle CW-022 kich muc thap (LOW = BAT, HIGH = TAT)
constexpr bool RELAY_ACTIVE_LOW = true;
// Bo duc lo test: 1-2-3-4 tuong duong GPIO 18, 3, 9, 10
const uint8_t RELAY_PINS[4] = {18, 3, 9, 10};
// Mach in PCB moi:
// const uint8_t RELAY_PINS[4] = {4, 5, 6, 7};

// Cam bien nhiet do/do am DHT11
constexpr uint8_t DHT_PIN = 5;
#define DHT_TYPE DHT11
DHT dht(DHT_PIN, DHT_TYPE);

// 4 nut nhan vat ly (mac dinh keo len noi bo INPUT_PULLUP)
const uint8_t BTN_PINS[4] = {1, 2, 42, 41};

// ===================== BIEN TRANG THAI =====================
WiFiClient espClient;
PubSubClient mqtt(espClient);

bool relayState[4] = {false, false, false, false};
float lastTempC = 0.0f;
float lastHumPct = 0.0f;
unsigned long lastDhtReadMs = 0;

bool lastBtnReading[4] = {HIGH, HIGH, HIGH, HIGH};
bool btnStableState[4] = {HIGH, HIGH, HIGH, HIGH};
unsigned long lastDebounceMs[4] = {0, 0, 0, 0};
const unsigned long DEBOUNCE_MS = 40;

float maxPowerW = 1500.0f;
bool overloadFlag = false;

unsigned long lastStatePubMs = 0;
unsigned long lastReconnectMs = 0;

void applyRelay(uint8_t idx, bool on) {
  relayState[idx] = on;
  uint8_t level = RELAY_ACTIVE_LOW ? (on ? LOW : HIGH) : (on ? HIGH : LOW);
  digitalWrite(RELAY_PINS[idx], level);
}

void readDhtSensor() {
  unsigned long now = millis();
  if (now - lastDhtReadMs < 2500) return;
  lastDhtReadMs = now;

  float t = dht.readTemperature();
  float h = dht.readHumidity();
  if (!isnan(t)) lastTempC = t;
  if (!isnan(h)) lastHumPct = h;
}

void publishState() {
  if (!mqtt.connected()) return;

  JsonDocument doc;
  doc["r1"] = relayState[0] ? 1 : 0;
  doc["r2"] = relayState[1] ? 1 : 0;
  doc["r3"] = relayState[2] ? 1 : 0;
  doc["r4"] = relayState[3] ? 1 : 0;
  // Tam de 0 cho PZEM-004T khi test bo khong; se dien gia tri that sau
  doc["v"] = 0.0;
  doc["i"] = 0.0;
  doc["p"] = 0.0;
  doc["e"] = 0.0;
  doc["t"] = lastTempC;
  doc["h"] = lastHumPct;
  doc["overload"] = overloadFlag;

  char buf[300];
  serializeJson(doc, buf);
  String topic = String(TOPIC_BASE) + "/state";
  mqtt.publish(topic.c_str(), buf, true);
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
    if (v >= 50.0f && v <= 5000.0f) {
      maxPowerW = v;
      Serial.printf("[CFG] maxPowerW = %.1f W\n", maxPowerW);
    }
  }
}

void handleButtons() {
  unsigned long now = millis();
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
}

void ensureMqttConnected() {
  if (WiFi.status() != WL_CONNECTED || mqtt.connected()) return;
  unsigned long now = millis();
  if (now - lastReconnectMs < 3000) return;
  lastReconnectMs = now;

  String clientId = "SPG-ESP32S3-" + String((uint32_t)ESP.getEfuseMac(), HEX);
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

  dht.begin();

  for (uint8_t i = 0; i < 4; i++) {
    pinMode(RELAY_PINS[i], OUTPUT);
    applyRelay(i, false);
    pinMode(BTN_PINS[i], INPUT_PULLUP);
  }

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  Serial.printf("[WiFi] Connecting to %s\n", WIFI_SSID);

  mqtt.setServer(MQTT_BROKER, MQTT_PORT);
  mqtt.setCallback(onMqttMessage);
  mqtt.setBufferSize(512);
}

void loop() {
  handleButtons();
  readDhtSensor();
  ensureMqttConnected();
  mqtt.loop();

  unsigned long now = millis();
  if (now - lastStatePubMs >= 2000) {
    lastStatePubMs = now;
    publishState();
  }
}
