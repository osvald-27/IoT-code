/*
Lab 3 - RFID Access Control with MQTT
ESP32 #2: DOOR CONTROLLER (MQTT subscriber + relay + built-in LED)
"S1 ON" -> unlock (relay + LED on) for UNLOCK_MS, then relock automatically
"S1 OFF" -> lock immediately
Library: PubSubClient (Nick O'Leary)
*/
#include <WiFi.h>
#include <PubSubClient.h>
// ---------- Pins ----------
#define RELAY_PIN 26
#define LED_PIN 17

// built-in LED on most ESP32 DevKit / NodeMCU boards
#define RELAY_ON HIGH
#define RELAY_OFF LOW
// many relay modules are active-LOW: swap HIGH/LOW if yours is
#define RELAY_OFF LOW
// ---------- Network settings (EDIT) ----------
const char* WIFI_SSID = "Battle";
const char* WIFI_PASS = "12345678";
const char* MQTT_HOST = "10.232.176.193";
// lab PC running Mosquitto (ipconfig)
const int MQTT_PORT = 1883;
const char* CLIENT_ID = "lab3-door-FE24A241";
// must differ from the reader
const char* TOPIC_CMD = "lab3/door/cmd";
const char* TOPIC_STATUS = "lab3/door/status";
const unsigned long UNLOCK_MS = 5000;
// door stays unlocked for 5 s
WiFiClient net;
PubSubClient mqtt(net);
bool unlocked = false;
unsigned long unlockUntil = 0;
void setDoor(bool open) {
unlocked = open;
digitalWrite(RELAY_PIN, open ? RELAY_ON : RELAY_OFF);
digitalWrite(LED_PIN, open ? HIGH : LOW);
mqtt.publish(TOPIC_STATUS, open ? "S1 is ON (unlocked)" : "S1 is OFF (locked)");
Serial.println(open ? "S1 ON -> relay energised, LED on" : "S1 OFF -> relay released, LED off");
}
void onMessage(char* topic, byte* payload, unsigned int len) {
String msg;
for (unsigned int i = 0; i < len; i++) msg += (char)payload[i];
msg.trim();
Serial.printf("Message on %s: %s\n", topic, msg.c_str());
if (msg == "S1 ON") {
setDoor(true);
unlockUntil = millis() + UNLOCK_MS;
} else if (msg == "S1 OFF") {
setDoor(false);
}
}
void connectWiFi() {
Serial.printf("Connecting to Wi-Fi %s", WIFI_SSID);
WiFi.mode(WIFI_STA);
WiFi.begin(WIFI_SSID, WIFI_PASS);
while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
Serial.printf("\nWi-Fi connected, IP %s\n", WiFi.localIP().toString().c_str());
}
void connectMQTT() {
while (!mqtt.connected()) {
Serial.printf("Connecting to MQTT broker %s ... ", MQTT_HOST);
// Last Will: broker announces if this controller drops off
if (mqtt.connect(CLIENT_ID, TOPIC_STATUS, 1, true, "door controller offline")) {
Serial.println("connected");
mqtt.subscribe(TOPIC_CMD, 1);
mqtt.publish(TOPIC_STATUS, "door controller online", true);
} else {
Serial.printf("failed (rc=%d), retry in 2 s\n", mqtt.state());
delay(2000);
}
}
}
void setup() {
Serial.begin(115200);
pinMode(RELAY_PIN, OUTPUT);
pinMode(LED_PIN, OUTPUT);
digitalWrite(RELAY_PIN, RELAY_OFF);
// fail-safe: start locked
digitalWrite(LED_PIN, LOW);
connectWiFi();
mqtt.setServer(MQTT_HOST, MQTT_PORT);
mqtt.setCallback(onMessage);
connectMQTT();
}
void loop() {
if (WiFi.status() != WL_CONNECTED) connectWiFi();
if (!mqtt.connected()) connectMQTT();
mqtt.loop();
if (unlocked && (long)(millis() - unlockUntil) >= 0) setDoor(false);
// auto-relock
}