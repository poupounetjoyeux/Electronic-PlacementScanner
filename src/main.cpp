#include "Arduino.h"
#include <Adafruit_NeoPixel.h>
#include <PubSubClient.h>
#include <ESP8266WiFi.h>
#include <ArduinoJson.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_PN532.h>
#include "Constants.h"

Adafruit_NeoPixel leds(8, LEDS_PIN, NEO_GRB);
WiFiClient wifiClient;
PubSubClient mqttClient(wifiClient);
JsonDocument jsonPayload;
Adafruit_PN532 nfcReader(PN532_SCK, PN532_MISO, PN532_MOSI, PN532_SS);

uint8_t uid[] = { 0, 0, 0, 0, 0, 0, 0 };
uint8_t uidLength;
bool displayAnimation = false;

void connectWifi() {
  delay(10);
  Serial.printf("Connecting to %s\n", WIFI_SSID);

  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.print("\nWiFi connected with IP address: ");
  Serial.println(WiFi.localIP());
  WiFi.setAutoReconnect(true);
  WiFi.persistent(true);
}

void connectMqtt() {
  while (!mqttClient.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (mqttClient.connect(DEVICE_NAME)) {
      Serial.println("MQTT connected");
      mqttClient.subscribe(USER_PLACED_TOPIC);
      Serial.printf("Topic %s subscribed\n", USER_PLACED_TOPIC);
    } else {
      Serial.print("failed, rc=");
      Serial.print(mqttClient.state());
      Serial.println(" try again in 3 seconds");   // Wait 5 seconds before retrying
      delay(3000);
    }
  }
}

void fillAnimation(uint32_t color) {
  leds.setPixelColor(7, color);
  leds.show();
  delay(ANIMATION_DELAY);

  leds.setPixelColor(7, 0);
  leds.setPixelColor(6, color);
  leds.show();
  delay(ANIMATION_DELAY);
  
  leds.setPixelColor(6, 0);
}

void onUserPlacedAnimation(uint32_t color) {
  fillAnimation(color);
  leds.setPixelColor(0, color);
  leds.show();
  delay(ANIMATION_DELAY);
  
  fillAnimation(color);
  leds.fill(color, 1, 2);
  leds.show();
  delay(ANIMATION_DELAY);
  
  fillAnimation(color);
  leds.fill(color, 3, 3);
  leds.show();
  delay(ANIMATION_TIMEOUT);

  leds.clear();
  leds.show();
}

void callback(char* topicP, byte* payload, unsigned int length) {
  String topic(topicP);
  if(topic == USER_PLACED_TOPIC) {
    displayAnimation = true;
    Serial.printf("Received a user placed update");
    deserializeJson(jsonPayload, payload);
    uint32_t color = Adafruit_NeoPixel::Color(
        jsonPayload["Red"].as<uint8_t>(),
        jsonPayload["Green"].as<uint8_t>(),
        jsonPayload["Blue"].as<uint8_t>(),
        jsonPayload["White"].as<uint8_t>());
    onUserPlacedAnimation(color);
    displayAnimation = false;
  } else {
    Serial.print("Received an unknown topic ");
    Serial.println(topic);
  }
}

void setupNfcReader() {
  Serial.println("Setupping NFC");
  nfcReader.begin();

  uint32_t versiondata = nfcReader.getFirmwareVersion();
  if (! versiondata) {
    Serial.print("Didn't find PN53x board");
    while (1); // halt
  }

  // Got ok data, print it out!
  Serial.print("Found chip PN5"); Serial.println((versiondata>>24) & 0xFF, HEX);
  Serial.print("Firmware ver. "); Serial.print((versiondata>>16) & 0xFF, DEC);
  Serial.print('.'); Serial.println((versiondata>>8) & 0xFF, DEC);
}

void initLeds() {
  leds.begin();
  leds.fill(Adafruit_NeoPixel::Color(0, 0, 255), 0, 8);
  leds.show();
  delay(3000);
  leds.clear();
  leds.show();
}

void setup()
{
    Serial.begin(115200);
    while (!Serial){
        delay(1);
    }
    Serial.println();

    Serial.println("Setupping LEDs");
    initLeds();
    Serial.println("LEDs setupped");

    setupNfcReader();
    connectWifi();

    mqttClient.setServer(WiFi.gatewayIP(), MQTT_PORT);
    mqttClient.setCallback(callback);
    connectMqtt();
    Serial.println("Device setupped");
}

uint32_t lastScan = millis() - (BETWEEN_SCAN_DELAY + 1);
void loop()
{
    if(!mqttClient.connected())
    {
        connectMqtt();
    }
    mqttClient.loop();

    if(!displayAnimation && millis() - lastScan > BETWEEN_SCAN_DELAY && nfcReader.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLength, 100)) {
      char payload[35];
      sprintf(payload, 
        "{\"NfcUid\":\"%02x%02x%02x%02x%02x%02x%02x\"}",
        uid[0],
        uid[1],
        uid[2],
        uid[3],
        uid[4],
        uid[5],
        uid[6]);
      mqttClient.publish(NFC_SCANNED_TOPIC, payload);
      Serial.println("Nfc scanned and message published");
      lastScan = millis();
    }
}