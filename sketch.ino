#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <DHT.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define DHTPIN 4
#define DHTTYPE DHT22
DHT dht(DHTPIN, DHTTYPE);

// Pin assignments
const int PIN_POT_VOLT  = 34; // Potentiometer 1: Simulated Cell/Pack Voltage
const int PIN_POT_CURR  = 35; // Potentiometer 2: Simulated Current Draw
const int PIN_POT_SOC   = 32; // Potentiometer 3: Simulated State of Charge
const int PIN_RELAY     = 25; // Contactor / Safety disconnect relay
const int PIN_BUZZER    = 26; // Warning buzzer
const int PIN_LED_GREEN = 18; // Normal Operation LED
const int PIN_LED_RED   = 19; // Fault LED

// Safety thresholds
const float VOLT_MAX = 4.25; // Max allowable cell voltage (V)
const float VOLT_MIN = 2.80; // Min cut-off cell voltage (V)
const float CURR_MAX = 45.0; // Overcurrent limit (Amps)
const float TEMP_MAX = 55.0; // Over-temperature limit (°C)

void setup() {
  Serial.begin(115200);

  pinMode(PIN_RELAY, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);

  // Default state: Relay connected (active LOW module logic)
  digitalWrite(PIN_RELAY, LOW);
  digitalWrite(PIN_BUZZER, LOW);
  digitalWrite(PIN_LED_GREEN, HIGH);
  digitalWrite(PIN_LED_RED, LOW);

  dht.begin();

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(15, 25);
  display.println(F("EV BMS Initializing"));
  display.display();
  delay(1500);
}

void loop() {
  // Read potentiometers (12-bit ADC: 0 - 4095)
  int rawVolt = analogRead(PIN_POT_VOLT);
  int rawCurr = analogRead(PIN_POT_CURR);
  int rawSoc  = analogRead(PIN_POT_SOC);

  // Scaled values
  float voltage = map(rawVolt, 0, 4095, 250, 450) / 100.0; // 2.50V - 4.50V
  float current = map(rawCurr, 0, 4095, 0, 600) / 10.0;     // 0.0A - 60.0A
  int soc       = map(rawSoc, 0, 4095, 0, 100);             // 0% - 100%

  // Read DHT22
  float temp = dht.readTemperature();
  if (isnan(temp)) temp = 25.0; // fallback if read fails

  // Evaluate Fault conditions
  bool fault = false;
  String faultMsg = "NORMAL";

  if (temp > TEMP_MAX) {
    fault = true;
    faultMsg = "OVERHEAT!";
  } else if (voltage > VOLT_MAX) {
    fault = true;
    faultMsg = "OVERVOLT!";
  } else if (voltage < VOLT_MIN) {
    fault = true;
    faultMsg = "UNDERVOLT!";
  } else if (current > CURR_MAX) {
    fault = true;
    faultMsg = "OVERCURR!";
  }

  // Actuator safety actions
  if (fault) {
    digitalWrite(PIN_RELAY, HIGH);  // Disconnect battery pack
    digitalWrite(PIN_LED_RED, HIGH);
    digitalWrite(PIN_LED_GREEN, LOW);
    tone(PIN_BUZZER, 1000);         // Sound warning tone
  } else {
    digitalWrite(PIN_RELAY, LOW);   // Re-engage contactor
    digitalWrite(PIN_LED_RED, LOW);
    digitalWrite(PIN_LED_GREEN, HIGH);
    noTone(PIN_BUZZER);
  }

  // Update OLED Display
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(F("EV BMS "));
  display.print(fault ? F("[FAULT]") : F("[OK]"));

  display.setCursor(0, 14);
  display.printf("V: %.2fV  I: %.1fA", voltage, current);

  display.setCursor(0, 28);
  display.printf("Temp: %.1f C", temp);

  display.setCursor(0, 42);
  display.printf("SOC : %d %%", soc);

  display.setCursor(0, 56);
  display.print(F("State: "));
  display.print(faultMsg);

  display.display();
  delay(300);
}