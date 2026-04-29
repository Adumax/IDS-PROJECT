#include <WiFi.h>
#include <PubSubClient.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <FastLED.h>
#include <ArduinoJson.h>

// WiFi configuration
const char* ssid = "RUC-IOT";
const char* password = "GiHa5934La";

// MQTT configuration
const char* mqttServer = "public.cloud.shiftr.io";
const int mqttPort = 1883;
const char* mqttUser = "public";
const char* mqttPassword = "public";
const char* mqttTopic = "esp32IDS/idsworld";


// Button configuration
const int buttonPin = 27;
bool lastButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// NeoPixel configuration
#define LED_PIN 17
#define NUM_LEDS 11
CRGB leds[NUM_LEDS];

// LCD
LiquidCrystal_I2C lcd(0x3F, 16, 2);

WiFiClient espClient;
PubSubClient client(espClient);

//Function to establish WIFI connection
void setup_wifi() {
  if (WiFi.status() == WL_CONNECTED) return;  // Already connected

//Display connection status on LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Connecting to");
  lcd.setCursor(0, 1);
  lcd.print("WiFi...");

  Serial.print("Connecting to WiFi...");
  WiFi.disconnect();
  WiFi.begin(ssid, password);

//Attempt connection for up to 10 seconds
  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 10000) {
    delay(500);
    Serial.print(".");
  }
  //Display result
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi reconnected!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Connected to");
    lcd.setCursor(0, 1);
    lcd.print("Internet");
  } else {
    Serial.println("\nWiFi reconnect failed!");
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("WiFi failed");
  }
}
//Callback function triggered when an MQTT message is received
void callback(char* topic, byte* payload, unsigned int length) {
  String msg = "";
  for (int i = 0; i < length; i++) { //Convert incoming byte payload to String
    msg += (char)payload[i];
  }
  //Print message to serial monitor
  Serial.print("Message arrived [");
  Serial.print(topic);
  Serial.print("] ");
  Serial.println(msg);

  // Display MQTT message on LCD
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("MQTT Msg:");
  lcd.setCursor(0, 1);
  lcd.print(msg.substring(0, 16));

  // Control NeoPixel

//Parse JSON message
  DynamicJsonDocument doc(1024);
  DeserializationError error = deserializeJson(doc, payload, length);

//Hvis JSON parsing fejler, så skal den printe
  if (error) {
    Serial.print("deserializeJson() failed: ");
    Serial.println(error.c_str());
    return;
  }
//Tjek om JSON indeholder de rigtige labels
  if (doc.containsKey("label") && doc.containsKey("confidence")) {
    String label = doc["label"].as<String>(); //Henter værdierne
    String confidence = doc["confidence"].as<String>(); //

    label.trim();
    confidence.trim();

    Serial.print("Label: ");
    Serial.println(label);
    Serial.print("Confidence: ");
    Serial.println(confidence);

  

    // Match labels to LED colours.
    if (label == "Fokuseret 1") {
      fill_solid(leds, NUM_LEDS, CRGB::Green);
      FastLED.show();
    }

    if (label == "Ufokuseret 1") {
      fill_solid(leds, NUM_LEDS, CRGB::Red);
      FastLED.show();
    }
    if (label == "Fokuseret 2") {
      fill_solid(leds, NUM_LEDS, CRGB::Green);
      FastLED.show();
    }

    if (label == "Ufokuseret 2") {
      fill_solid(leds, NUM_LEDS, CRGB::Red);
      FastLED.show();
       }
       if (label == "Baggrund") {
        fill_solid(leds, NUM_LEDS, CRGB::Blue);
        FastLED.show();
       }
  } else {
    Serial.println("Invalid JSON format (missing label or confidence)");
  }
}
// Function to reconnect to MQTT broker if connection is lost
void reconnect() {
  while (!client.connected()) {
    Serial.print("Attempting MQTT connection...");
    if (client.connect("ESP32Client", mqttUser, mqttPassword)) {
      Serial.println("connected");
      client.subscribe(mqttTopic);
    } else {
      Serial.print("failed, rc=");
      Serial.print(client.state());
      Serial.println(" retrying in 5 seconds...");
      delay(5000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(buttonPin, INPUT_PULLUP);

  // Initialize NeoPixel
  FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, NUM_LEDS);
  leds[0] = CRGB::Black;
  FastLED.show();

  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Starting...");

  setup_wifi();
  client.setServer(mqttServer, mqttPort);
  client.setCallback(callback);
}

void loop() {
  // WiFi status handling
  if (WiFi.status() != WL_CONNECTED) {
    setup_wifi();
  }

  if (!client.connected()) {
    reconnect();
  }
  client.loop();

  // Button press to publish message
  bool buttonState = digitalRead(buttonPin);
  if (buttonState == LOW && lastButtonState == HIGH) {
    if (millis() - lastDebounceTime > debounceDelay) {
      Serial.println("Button pressed! Sending MQTT message...");
      client.publish(mqttTopic, "Button Pressed");

      // Optional: Show on LCD when sending
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Sent:");
      lcd.setCursor(0, 1);
      lcd.print("Button Pressed");

      lastDebounceTime = millis();
    }
  }
  lastButtonState = buttonState;
}
