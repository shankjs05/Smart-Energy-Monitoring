#include <PZEM004Tv30.h>
#include <DHT.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include "ThingSpeak.h"
#include <SPI.h>
#include <SD.h>

// PINS
#define PZEM_RX_PIN 16
#define PZEM_TX_PIN 17
#define DHT_PIN 4
#define DHT_TYPE DHT22
#define RELAY_PIN 26
#define BUZZER_PIN 27
#define OLED_SDA 21
#define OLED_SCL 22
#define SD_CS 5

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// SAFETY LIMITS
#define TEMP_THRESHOLD 40.0
#define MIN_VOLTAGE 200.0
#define MAX_VOLTAGE 250.0
#define MIN_FREQUENCY 49.0
#define MAX_FREQUENCY 51.0

// WIFI: configure locally; never commit real credentials.
const char* ssid = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

// THINGSPEAK: configure locally.
unsigned long channelNumber = 3392828;
const char* writeAPIKey = "YOUR_WRITE_API_KEY";

// OBJECTS
HardwareSerial pzemSerial(2);
PZEM004Tv30 pzem(pzemSerial, PZEM_RX_PIN, PZEM_TX_PIN);
DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient client;

// GLOBAL VARIABLES
bool relayState = false;
unsigned long previousMillis = 0;
unsigned long tempFaultStart = 0;
unsigned long lastThingSpeakUpdate = 0;
const unsigned long SAMPLE_INTERVAL = 500;
const unsigned long THINGSPEAK_INTERVAL = 15000;

// RELAY CONTROL
void setRelay(bool state) {
  digitalWrite(RELAY_PIN, state ? LOW : HIGH);
  relayState = state;
}

// WIFI CONNECT
void connectWiFi() {
  Serial.print("Connecting WiFi");
  WiFi.begin(ssid, password);
  unsigned long startTime = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
    if (millis() - startTime > 10000) {
      Serial.println(" WiFi Failed");
      return;
    }
  }
  Serial.println(" Connected");
}

// OLED UPDATE
void updateOLED(float voltage, float current, float power, float frequency, float temp, bool unsafe) {
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("V:");
  display.print(voltage, 0);
  display.setCursor(64, 0);
  display.print("I:");
  display.print(current, 1);
  display.setCursor(0, 16);
  display.print("P:");
  display.print(power, 0);
  display.setCursor(64, 16);
  display.print("F:");
  display.print(frequency, 1);
  display.setCursor(0, 32);
  display.print("T:");
  display.print(temp, 1);
  display.print("C");
  display.setCursor(64, 32);
  display.print("R:");
  display.print(relayState ? "ON" : "OFF");
  display.setCursor(0, 50);
  if (unsafe) {
    display.print("FAULT! LOAD OFF");
  } else {
    display.print("SAFE");
  }
  display.display();
}

// SAVE TO SD CARD
void saveToSD(float voltage, float current, float power, float frequency, float temp) {
  File file = SD.open("/energy_log.csv", FILE_APPEND);
  if (file) {
    file.print(voltage);   file.print(",");
    file.print(current);   file.print(",");
    file.print(power);     file.print(",");
    file.print(frequency); file.print(",");
    file.print(temp);      file.print(",");
    file.println(relayState ? 1 : 0);
    file.close();
    Serial.println("Saved to SD");
  } else {
    Serial.println("SD Write Failed");
  }
}

// SETUP
void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);   // relay OFF initially
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, HIGH);   // OFF initially
  dht.begin();
  Wire.begin(OLED_SDA, OLED_SCL);
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED FAIL");
    while (true);
  }
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE);
  display.setCursor(10, 20);
  display.println("OLED OK");
  display.display();
  connectWiFi();
  ThingSpeak.begin(client);
  delay(2000);

  if (!SD.begin(SD_CS)) {
    Serial.println("SD Card Failed");
  } else {
    Serial.println("SD Card OK");
    if (!SD.exists("/energy_log.csv")) {
      File file = SD.open("/energy_log.csv", FILE_WRITE);
      if (file) {
        file.println("Voltage,Current,Power,Frequency,Temperature,Relay");
        file.close();
      }
    }
  }
  setRelay(false);
  connectWiFi();
  ThingSpeak.begin(client);
}

// LOOP
void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    connectWiFi();
  }
  if (millis() - previousMillis < SAMPLE_INTERVAL) return;
  previousMillis = millis();

  float voltage   = pzem.voltage();
  float current   = pzem.current();
  float power     = pzem.power();
  float frequency = pzem.frequency();
  if (isnan(voltage))   voltage = 0;
  if (isnan(current))   current = 0;
  if (isnan(power))     power = 0;
  if (isnan(frequency)) frequency = 0;

  float temp = dht.readTemperature();
  if (isnan(temp)) temp = 0;

  bool tempUnsafe = false;
  if (temp >= TEMP_THRESHOLD) {
    if (tempFaultStart == 0) {
      tempFaultStart = millis();
    }
    if (millis() - tempFaultStart >= 3000) {
      tempUnsafe = true;
    }
  } else {
    tempFaultStart = 0;
  }

  bool voltageUnsafe = false;
  if (voltage > 100) {
    if (voltage < MIN_VOLTAGE || voltage > MAX_VOLTAGE) {
      voltageUnsafe = true;
    }
  }

  bool frequencyUnsafe = false;
  if (frequency > 0) {
    if (frequency < MIN_FREQUENCY || frequency > MAX_FREQUENCY) {
      frequencyUnsafe = true;
    }
  }

  bool unsafeCondition = tempUnsafe || voltageUnsafe || frequencyUnsafe;
  digitalWrite(BUZZER_PIN, unsafeCondition ? LOW : HIGH);
  // Relay ON during fault -> load OFF in the prototype wiring.
  setRelay(unsafeCondition);
  updateOLED(voltage, current, power, frequency, temp, unsafeCondition);

  if (millis() - lastThingSpeakUpdate >= THINGSPEAK_INTERVAL) {
    lastThingSpeakUpdate = millis();
    saveToSD(voltage, current, power, frequency, temp);
    ThingSpeak.setField(1, voltage);
    ThingSpeak.setField(2, current);
    ThingSpeak.setField(3, power);
    ThingSpeak.setField(4, temp);
    ThingSpeak.setField(5, relayState ? 1 : 0);
    ThingSpeak.setField(6, frequency);
    int x = ThingSpeak.writeFields(channelNumber, writeAPIKey);
    if (x == 200) {
      Serial.println("ThingSpeak update successful");
    } else {
      Serial.print("ThingSpeak error code: ");
      Serial.println(x);
    }
  }
}
