/*
 * =====================================================================
 * ARDUINO UNO SMART IRRIGATION SYSTEM WITH 0.96" OLED & 5V RELAY MODULE
 * =====================================================================
 * Microcontroller: Arduino Uno (ATmega328P) on COM13
 *
 * Hardware Pinout (Arduino Uno):
 *   - Soil Moisture Sensor (Analog AOUT) -> Analog Pin A0 (0 to 1023)
 *   - 5V Relay Module (Control IN)        -> Digital Pin 3 (D3)
 *   - 0.96" I2C OLED Display (SSD1306 128x64):
 *       * SDA -> Pin A4 (or dedicated SDA pin)
 *       * SCL -> Pin A5 (or dedicated SCL pin)
 *       * VCC -> 5V Pin
 *       * GND -> GND Pin
 *
 * 5V Relay Module Wiring:
 *   - Control Header:
 *       * IN  (Signal)   -> Digital Pin 3 (D3)
 *       * VCC (Power)    -> Arduino Uno 5V Pin
 *       * GND (Ground)   -> Arduino Uno GND Pin
 *   - High-Voltage / Load Screw Terminals:
 *       * COM (Common)   -> 9V Battery Snap (+) Red wire
 *       * NO  (Normally Open) -> Mini DC Water Pump (+) Red wire
 *       * (NC is left unconnected)
 *   - Direct Ground Return:
 *       * 9V Battery Snap (-) Black wire -> Mini DC Water Pump (-) Black wire directly
 *
 * Control Logic (Direct Bang-Bang Switch | Zero Timers):
 *   - 10-bit ADC Range: 0 to 1023
 *   - Threshold: 600
 *   - Soil DRY   (ADC < 600)  -> Relay Closes (PUMP ON)  -> Starts Watering
 *   - Soil MOIST (ADC >= 600) -> Relay Opens  (PUMP OFF) -> Stops Watering
 *
 * Relay Polarity:
 *   - Active-HIGH (HIGH = ON, LOW = OFF):
 *       * Digital Pin 3 HIGH -> Relay ON (COM connected to NO) -> Pump Runs
 *       * Digital Pin 3 LOW  -> Relay OFF (Open) -> Pump Stops
 * =====================================================================
 */

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ---------------------- PIN ASSIGNMENTS ------------------------
const uint8_t PIN_SOIL_ANALOG = A0; // Soil sensor analog output -> Analog Pin A0
const uint8_t PIN_RELAY       = 3;  // 5V Relay Module IN Signal -> Digital Pin 3

// ---------------------- RELAY POLARITY -------------------------
// Active-HIGH 5V relay module (HIGH = ON, LOW = OFF).
// If your relay module is Active-LOW, flip these two definitions.
#define RELAY_ON   HIGH
#define RELAY_OFF  LOW

// ---------------------- OLED CONFIGURATION ---------------------
#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define SCREEN_ADDRESS 0x3C // Standard I2C OLED Address (0x3C or 0x3D)

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ---------------------- COMPARATOR THRESHOLD -------------------
const int THRESHOLD_MOISTURE = 600; // 10-bit ADC threshold (0 to 1023)

int lastState = -1;
int latestADC = 1023;
bool currentPumpState = false;
unsigned long lastDisplayUpdate = 0;

// Update 0.96" OLED Screen UI
void updateDisplay(int adc, bool pumpOn) {
  display.clearDisplay();

  // 1. Header Banner
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(14, 2);
  display.print(F("SMART IRRIGATION"));
  display.drawLine(0, 11, 127, 11, SSD1306_WHITE);

  // 2. Moisture ADC Value
  display.setCursor(0, 15);
  display.print(F("Moisture ADC: "));
  display.print(adc);

  // 3. Soil Condition Text
  display.setCursor(0, 27);
  display.print(F("Soil: "));
  if (adc < THRESHOLD_MOISTURE) {
    display.print(F("DRY (PUMP ON)"));
  } else {
    display.print(F("MOIST (OK)"));
  }

  // 4. Moisture Visual Progress Gauge Bar (200=Dry, 950=Wet)
  int barWidth = map(constrain(adc, 200, 950), 200, 950, 0, 124);
  display.drawRect(0, 38, 128, 7, SSD1306_WHITE);
  display.fillRect(2, 40, barWidth, 3, SSD1306_WHITE);

  // 5. Pump Status Indicator Banner
  if (pumpOn) {
    display.fillRoundRect(0, 48, 128, 15, 3, SSD1306_WHITE);
    display.setTextColor(SSD1306_BLACK, SSD1306_WHITE);
    display.setCursor(18, 52);
    display.print(F(">>> PUMP: ON <<<"));
  } else {
    display.drawRoundRect(0, 48, 128, 15, 3, SSD1306_WHITE);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(32, 52);
    display.print(F("PUMP: OFF"));
  }

  display.display();
}

void setup() {
  // 1. Configure Relay Pin (Hold OFF during boot to prevent startup clicking)
  digitalWrite(PIN_RELAY, RELAY_OFF);
  pinMode(PIN_RELAY, OUTPUT);
  digitalWrite(PIN_RELAY, RELAY_OFF);

  // 2. Serial Communication (115200 baud)
  Serial.begin(115200);
  Serial.println(F("========================================"));
  Serial.println(F(" ARDUINO UNO SMART IRRIGATION SYSTEM"));
  Serial.println(F(" Actuator: 5V Relay Module on Pin 3"));
  Serial.println(F(" Sensor  : Soil Moisture on Analog A0"));
  Serial.println(F(" Display : 0.96\" I2C OLED (SDA A4 / SCL A5)"));
  Serial.println(F(" Threshold: 600 (10-bit ADC 0-1023)"));
  Serial.println(F("========================================"));

  // 3. Initialize I2C Bus & OLED Display
  Wire.begin();
  if (!display.begin(SSD1306_SWITCHCAPVCC, SCREEN_ADDRESS)) {
    Serial.println(F("Warning: SSD1306 OLED allocation failed (check address 0x3C)"));
  } else {
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(14, 20);
    display.println(F("SMART IRRIGATION"));
    display.setCursor(22, 38);
    display.println(F("5V RELAY & UNO"));
    display.display();
    delay(1000);
  }
}

void loop() {
  // 1. Fast 8-sample ADC average on Pin A0 to filter noise
  long sum = 0;
  for (int i = 0; i < 8; i++) {
    sum += analogRead(PIN_SOIL_ANALOG);
    delay(2);
  }
  latestADC = sum / 8;

  // -------------------------------------------------------------
  // DIRECT COMPARATOR SWITCH AT 600 (10-bit ADC)
  // -------------------------------------------------------------
  // Soil is DRY (ADC < 600): Energize relay -> Pump ON
  if (latestADC < THRESHOLD_MOISTURE) {
    digitalWrite(PIN_RELAY, RELAY_ON); // Relay ON -> Pump ON
    currentPumpState = true;

    if (lastState != 1) {
      Serial.print(F("ADC: "));
      Serial.print(latestADC);
      Serial.println(F(" -> Soil DRY (ADC < 600)! Relay ON (Pump RUNS)"));
      lastState = 1;
    }
  }
  // Soil is MOIST / WET (ADC >= 600): De-energize relay -> Pump OFF
  else {
    digitalWrite(PIN_RELAY, RELAY_OFF); // Relay OFF -> Pump OFF
    currentPumpState = false;

    if (lastState != 0) {
      Serial.print(F("ADC: "));
      Serial.print(latestADC);
      Serial.println(F(" -> Soil MOIST (ADC >= 600)! Relay OFF (Pump STOPS)"));
      lastState = 0;
    }
  }

  // 2. Refresh OLED and Serial Telemetry every 500ms
  unsigned long now = millis();
  if (now - lastDisplayUpdate >= 500) {
    lastDisplayUpdate = now;
    updateDisplay(latestADC, currentPumpState);

    Serial.print(F("LIVE -> ADC: "));
    Serial.print(latestADC);
    Serial.print(F(" | Threshold: "));
    Serial.print(THRESHOLD_MOISTURE);
    Serial.print(F(" | Relay Pin 3: "));
    Serial.println(currentPumpState ? F("ACTIVE (PUMP ON)") : F("INACTIVE (PUMP OFF)"));
  }

  delay(20);
}
