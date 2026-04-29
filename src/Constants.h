#ifndef HEADER_CONSTANTS
#define HEADER_CONSTANTS

#define MQTT_PORT 1883

#define WIFI_SSID "Mariage"
#define WIFI_PASS "MorganeQuentin73"

#define DEVICE_NAME "Scanner2"
#define NFC_SCANNED_TOPIC DEVICE_NAME"/nfc_scanned"
#define USER_PLACED_TOPIC DEVICE_NAME"/user_placed"

#define ANIMATION_DELAY 800
#define ANIMATION_TIMEOUT 6000
#define BETWEEN_SCAN_DELAY 2000

// NFC pins
#define PN532_SCK  D2
#define PN532_MOSI D4
#define PN532_SS   D6
#define PN532_MISO D5

// LEDs pins
#define LEDS_PIN   D1

#endif