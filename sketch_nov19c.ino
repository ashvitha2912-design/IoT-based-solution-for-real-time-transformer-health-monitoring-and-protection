#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ZMPT101B.h>

// -----------------------------
// LCD CONFIG
// -----------------------------
LiquidCrystal_I2C lcd(0x27, 16, 2);

// -----------------------------
// PIN CONFIG
// -----------------------------
#define VOLTAGE_PIN A0   // ZMPT101B
#define CURRENT_PIN A1   // ACS712
#define RELAY_PIN 5      // Relay output

// -----------------------------
// ZMPT101B SENSOR CONFIG
// -----------------------------
#define ZMPT_SENSITIVITY 500.0f   // Adjust after calibration
ZMPT101B voltageSensor(VOLTAGE_PIN, 50.0); // 50 Hz AC

// -----------------------------
// ACS712 CURRENT SENSOR CONFIG
// -----------------------------
float ACS712_SENSITIVITY = 0.100;  // For 20A module (100 mV/A)
float ACS712_ZERO = 2.5;           // Auto-calibrated in setup()

// -----------------------------
// PROTECTION THRESHOLDS
// -----------------------------
float UNDER_VOLTAGE = 180.0;
float OVER_VOLTAGE  = 230.0;
float OVER_CURRENT  = 10.0;

void setup() {

  Serial.begin(9600);

  // LCD INIT
  lcd.init();
  lcd.backlight();

  // ZMPT INIT
  voltageSensor.setSensitivity(ZMPT_SENSITIVITY);

  // Relay
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);   // Relay OFF on startup

  // Welcome
  lcd.setCursor(0, 0);
  lcd.print(" Smart Transformer ");
  lcd.setCursor(0, 1);
  lcd.print(" Health System ");
  delay(2000);
  lcd.clear();

  // -----------------------------
  // ACS712 Auto Calibration
  // -----------------------------
  long sum = 0;
  for (int i = 0; i < 500; i++) {
    sum += analogRead(CURRENT_PIN);
  }
  ACS712_ZERO = (sum / 500.0) * (5.0 / 1023.0);  // midpoint voltage
}

void loop() {

  // -----------------------------
  // Voltage Reading (ZMPT101B)
  // -----------------------------
  float voltage = voltageSensor.getRmsVoltage();

  // -----------------------------
  // Current Reading (ACS712)
  // -----------------------------
  long sumSq = 0;
  for (int i = 0; i < 200; i++) {
    int raw = analogRead(CURRENT_PIN);
    float vOut = (raw * 5.0) / 1023.0;
    float current = (vOut - ACS712_ZERO) / ACS712_SENSITIVITY;
    sumSq += current * current * 1000;
    delayMicroseconds(200);
  }
  float Irms = sqrt(sumSq / 200.0 / 1000.0);

  // -----------------------------
  // LCD Display
  // -----------------------------
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("V:");
  lcd.print(voltage, 1);
  lcd.print(" I:");
  lcd.print(Irms, 2);

  // -----------------------------
  // PROTECTION LOGIC
  // -----------------------------
  if (voltage < UNDER_VOLTAGE) {
    lcd.setCursor(0, 1);
    lcd.print("Under Voltage ");
    digitalWrite(RELAY_PIN, LOW);
  }
  else if (voltage > OVER_VOLTAGE) {
    lcd.setCursor(0, 1);
    lcd.print("Over Voltage  ");
    digitalWrite(RELAY_PIN, LOW);
  }
  else if (Irms > OVER_CURRENT) {
    lcd.setCursor(0, 1);
    lcd.print("Over Current  ");
    digitalWrite(RELAY_PIN, LOW);
  }
  else {
    lcd.setCursor(0, 1);
    lcd.print("Normal        ");
    digitalWrite(RELAY_PIN, HIGH);
  }

  // Debug
  Serial.print("Voltage: ");
  Serial.print(voltage);
  Serial.print(" V  | Current: ");
  Serial.print(Irms);
  Serial.println(" A");

  delay(500);
}
