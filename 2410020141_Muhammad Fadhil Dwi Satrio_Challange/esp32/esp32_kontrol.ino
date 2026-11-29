#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>


// Wokwi-GUEST only exists in the simulator; a real board needs a 2.4 GHz network
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const int WIFI_CHANNEL = 6; // channel 6 makes the Wokwi connection much faster
const char* MQTT_HOST = "broker.emqx.io";
const int MQTT_PORT = 1883;

const char* TOPIC_TEMP = "iot/2410020141/sensor/suhu";
const char* TOPIC_RELAY = "iot/2410020141/aktuator/relay";
const char* TOPIC_PWM = "iot/2410020141/aktuator/pwm";
const char* TOPIC_RELAY_STATUS = "iot/2410020141/status/relay";
const char* TOPIC_PWM_STATUS = "iot/2410020141/status/pwm";
const char* TOPIC_ONLINE = "iot/2410020141/status/online";
const char* TOPIC_ALARM = "iot/2410020141/alarm/suhu";

const int DHT_PIN = 15;
const int RELAY_PIN = 26;
const int LED_PIN = 2;
// Wokwi's relay module switches on HIGH; most real 5 V modules switch on LOW, so swap these for one
const int RELAY_ON = HIGH;
const int RELAY_OFF = LOW;
const unsigned long PUBLISH_INTERVAL_MS = 5000;
const float ALARM_THRESHOLD = 35.0;

DHT dht(DHT_PIN, DHT22);
WiFiClient net;
PubSubClient mqtt(net);
unsigned long lastPublish = 0;
bool relayOn = false;
int pwmValue = 0;


void connectWifi() {
  Serial.printf("Menghubungkan WiFi %s", WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);
  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    // retry from scratch if it hangs for 15 seconds
    if (millis() - start > 15000) {
      Serial.println("\nTimeout, mencoba lagi...");
      WiFi.disconnect();
      delay(500);
      WiFi.begin(WIFI_SSID, WIFI_PASS, WIFI_CHANNEL);
      start = millis();
    }
  }
  Serial.printf("\nWiFi terhubung, IP %s\n", WiFi.localIP().toString().c_str());
}


void publishStatus() {
  mqtt.publish(TOPIC_RELAY_STATUS, relayOn ? "ON" : "OFF", true);
  mqtt.publish(TOPIC_PWM_STATUS, String(pwmValue).c_str(), true);
}


void setRelay(bool on) {
  relayOn = on;
  digitalWrite(RELAY_PIN, on ? RELAY_ON : RELAY_OFF);
  mqtt.publish(TOPIC_RELAY_STATUS, on ? "ON" : "OFF", true);
  Serial.printf("Relay %s\n", on ? "ON" : "OFF");
}


void setPwm(int value) {
  pwmValue = value;
  analogWrite(LED_PIN, value);
  mqtt.publish(TOPIC_PWM_STATUS, String(value).c_str(), true);
  Serial.printf("PWM LED %d\n", value);
}


void onMessage(char* topic, byte* payload, unsigned int length) {
  String message;
  for (unsigned int i = 0; i < length; i++) {
    message += (char)payload[i];
  }
  message.trim();
  Serial.printf("Pesan masuk [%s]: %s\n", topic, message.c_str());

  if (strcmp(topic, TOPIC_RELAY) == 0) {
    if (message == "ON") {
      setRelay(true);
    } else if (message == "OFF") {
      setRelay(false);
    } else {
      Serial.println("Perintah relay tidak dikenal");
    }
  } else if (strcmp(topic, TOPIC_PWM) == 0) {
    char* end;
    long value = strtol(message.c_str(), &end, 10);
    if (message.length() == 0 || *end != '\0' || value < 0 || value > 255) {
      Serial.println("Nilai PWM harus 0-255");
      return;
    }
    setPwm(value);
  }
}


void connectMqtt() {
  // public broker kicks the older session when two clients share an ID
  String clientId = "esp32-2410020141-" + String((uint32_t)esp_random(), HEX);
  while (!mqtt.connected()) {
    Serial.printf("Menghubungkan MQTT %s", MQTT_HOST);
    // broker publishes "offline" for us if the board drops without saying goodbye
    if (mqtt.connect(clientId.c_str(), TOPIC_ONLINE, 1, true, "offline")) {
      Serial.println(" OK");
      mqtt.publish(TOPIC_ONLINE, "online", true);
      mqtt.subscribe(TOPIC_RELAY);
      mqtt.subscribe(TOPIC_PWM);
      publishStatus();
    } else {
      Serial.printf(" gagal (rc=%d), coba lagi 2 detik\n", mqtt.state());
      delay(2000);
    }
  }
}


void publishTemperature() {
  float temp = dht.readTemperature();
  if (isnan(temp)) {
    Serial.println("Gagal membaca DHT22");
    return;
  }
  char payload[8];
  snprintf(payload, sizeof(payload), "%.1f", temp);
  mqtt.publish(TOPIC_TEMP, payload);
  Serial.printf("Suhu %s C -> %s\n", payload, TOPIC_TEMP);

  if (temp > ALARM_THRESHOLD) {
    char alarmMsg[24];
    snprintf(alarmMsg, sizeof(alarmMsg), "ALARM: %.1f", temp);
    mqtt.publish(TOPIC_ALARM, alarmMsg);
    Serial.printf("%s -> %s\n", alarmMsg, TOPIC_ALARM);
  }
}


void setup() {
  Serial.begin(115200);
  digitalWrite(RELAY_PIN, RELAY_OFF); // set level before OUTPUT so the relay does not click on boot
  pinMode(RELAY_PIN, OUTPUT);
  analogWrite(LED_PIN, 0);
  dht.begin();

  connectWifi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setCallback(onMessage);
  mqtt.setKeepAlive(60);
  mqtt.setSocketTimeout(15);
}


void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWifi();
  }
  if (!mqtt.connected()) {
    Serial.printf("MQTT putus (state=%d), menyambung ulang\n", mqtt.state());
    connectMqtt();
  }
  mqtt.loop();

  if (millis() - lastPublish >= PUBLISH_INTERVAL_MS) {
    lastPublish = millis();
    publishTemperature();
  }
}
