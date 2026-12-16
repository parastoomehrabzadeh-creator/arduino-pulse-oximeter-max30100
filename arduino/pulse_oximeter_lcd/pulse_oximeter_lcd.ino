/*
  Arduino Pulse Oximeter Prototype
  --------------------------------
  Hardware:
  - Arduino UNO / ATmega328P
  - MAX30100 pulse oximeter sensor module
  - 16x2 LCD with I2C backpack

  This code reads heart rate and SpO2 from the MAX30100 sensor and displays
  the values on a 16x2 I2C LCD. It is based on a bachelor project prototype
  and has been cleaned for GitHub portfolio use.

  Libraries (compiled with):
  - MAX30100lib 1.2.1 (OXullo Intersecans)
  - LiquidCrystal I2C 1.1.2 (Frank de Brabander)
  - Wire (bundled with Arduino AVR Boards 1.8.8)

  Important:
  This is an educational prototype and is not intended for medical diagnosis,
  treatment, or clinical decision-making.
*/

#include <Wire.h>
#include <MAX30100_PulseOximeter.h>
#include <LiquidCrystal_I2C.h>

// -------------------- Configuration --------------------
#define REPORTING_PERIOD_MS 1000
#define LCD_I2C_ADDRESS 0x27
#define LCD_COLUMNS 16
#define LCD_ROWS 2

// MAX30100lib sets the I2C clock to 400 kHz in pox.begin(). The PCF8574 chip
// on common I2C LCD backpacks is specified for 100 kHz, so the clock is set
// back to 100 kHz after the sensor has been initialized.
#define I2C_CLOCK_HZ 100000UL
// Release the bus instead of hanging forever if an I2C transfer gets stuck.
#define I2C_TIMEOUT_US 25000UL

// Sensor health check: the mode configuration register (0x06) must still hold
// the SpO2 + heart rate mode (0x03) that pox.begin() writes. After a short power
// loss the registers reset and the sensor sits idle while still answering on I2C.
// The register, address and mode values come from MAX30100lib
// (MAX30100_REG_MODE_CONFIGURATION, MAX30100_I2C_ADDRESS, MAX30100_MODE_SPO2_HR).
#define MAX30100_MODE_MASK 0x07

// Plausibility limits for displayed values. Outside these, "--" is shown.
#define HR_MIN_BPM 30
#define HR_MAX_BPM 220
#define SPO2_MIN_PERCENT 1
#define SPO2_MAX_PERCENT 100

// If no beat is detected for this long, the "Place finger" prompt returns.
#define NO_BEAT_TIMEOUT_MS 5000UL
// Retry interval when the sensor is not found.
#define SENSOR_RETRY_MS 3000UL

LiquidCrystal_I2C lcd(LCD_I2C_ADDRESS, LCD_COLUMNS, LCD_ROWS);
PulseOximeter pox;

uint32_t lastReportTime = 0;
uint32_t lastBeatTime = 0;
bool beatSeen = false;

// Last text written to each LCD row, so unchanged rows are not rewritten.
char lcdRows[LCD_ROWS][LCD_COLUMNS + 1];

// -------------------- Callback --------------------
void onBeatDetected() {
  lastBeatTime = millis();
  beatSeen = true;
  Serial.println(F("Beat detected"));
}

// -------------------- LCD Helpers --------------------
// Writes one full row (padded with spaces) only if its text changed.
// No lcd.clear() is used, which avoids flicker and the 2 ms clear delay.
void lcdWriteRow(uint8_t row, const char *text) {
  char padded[LCD_COLUMNS + 1];
  uint8_t i = 0;
  for (; i < LCD_COLUMNS && text[i] != '\0'; ++i) {
    padded[i] = text[i];
  }
  for (; i < LCD_COLUMNS; ++i) {
    padded[i] = ' ';
  }
  padded[LCD_COLUMNS] = '\0';

  if (strcmp(padded, lcdRows[row]) == 0) {
    return;
  }

  lcd.setCursor(0, row);
  lcd.print(padded);
  strcpy(lcdRows[row], padded);
}

void lcdShowMessage(const __FlashStringHelper *line0, const __FlashStringHelper *line1) {
  char buffer[LCD_COLUMNS + 1];

  strncpy_P(buffer, (const char *)line0, LCD_COLUMNS);
  buffer[LCD_COLUMNS] = '\0';
  lcdWriteRow(0, buffer);

  strncpy_P(buffer, (const char *)line1, LCD_COLUMNS);
  buffer[LCD_COLUMNS] = '\0';
  lcdWriteRow(1, buffer);
}

// -------------------- Value Helpers --------------------
bool isHeartRateValid(float heartRate) {
  return heartRate >= HR_MIN_BPM && heartRate <= HR_MAX_BPM;
}

bool isSpO2Valid(uint8_t spo2) {
  return spo2 >= SPO2_MIN_PERCENT && spo2 <= SPO2_MAX_PERCENT;
}

bool hasRecentBeat() {
  return beatSeen && (millis() - lastBeatTime < NO_BEAT_TIMEOUT_MS);
}

// Writes the value right-aligned in 3 characters, or " --" when invalid.
void formatValue(char *out, bool valid, int value) {
  if (valid) {
    snprintf(out, 4, "%3d", value);
  } else {
    strcpy(out, " --");
  }
}

// -------------------- Output --------------------
void showMeasurement(float heartRate, uint8_t spo2) {
  char value[4];
  char line[LCD_COLUMNS + 1];

  // Round only after the range check, so an out-of-range float is never cast.
  bool hrValid = isHeartRateValid(heartRate);
  formatValue(value, hrValid, hrValid ? (int)(heartRate + 0.5) : 0);
  snprintf(line, sizeof(line), "HR:   %s bpm", value);
  lcdWriteRow(0, line);

  // Keep sampling between the two LCD rows so the sensor FIFO is drained.
  pox.update();

  formatValue(value, isSpO2Valid(spo2), spo2);
  snprintf(line, sizeof(line), "SpO2: %s %%", value);
  lcdWriteRow(1, line);
}

void printSerialMeasurement(float heartRate, uint8_t spo2, bool fingerPrompt) {
  Serial.print(F("Heart rate: "));
  if (!fingerPrompt && isHeartRateValid(heartRate)) {
    Serial.print((int)(heartRate + 0.5));
  } else {
    Serial.print(F("--"));
  }

  Serial.print(F(" bpm | SpO2: "));
  if (!fingerPrompt && isSpO2Valid(spo2)) {
    Serial.print(spo2);
  } else {
    Serial.print(F("--"));
  }
  Serial.print(F(" %"));

  if (fingerPrompt) {
    Serial.print(F(" | no beat for 5 s, place finger on sensor"));
  }
  Serial.println();
}

// -------------------- Sensor --------------------
// Starts the sensor and restores this sketch's settings. Returns false if
// the MAX30100 is not found.
bool startSensor() {
  bool started = pox.begin();

  // pox.begin() calls Wire.begin() and sets 400 kHz before it checks the
  // sensor, so restore our settings even when the sensor was not found.
  Wire.setClock(I2C_CLOCK_HZ);
  Wire.setWireTimeout(I2C_TIMEOUT_US, true);

  if (!started) {
    return false;
  }

  // LED current can be adjusted depending on sensor placement and signal quality.
  pox.setIRLedCurrent(MAX30100_LED_CURR_7_6MA);
  pox.setOnBeatDetectedCallback(onBeatDetected);

  beatSeen = false;
  return true;
}

// Retries until the sensor answers, keeping the error visible on the LCD.
void startSensorWithRetry() {
  while (!startSensor()) {
    Serial.println(F("MAX30100 not found. Check wiring and power. Retrying..."));
    lcdShowMessage(F("MAX30100 ERROR"), F("Check wiring"));
    delay(SENSOR_RETRY_MS);
  }
  Serial.println(F("MAX30100 initialized successfully."));
}

// Reads one MAX30100 register. Returns false if the I2C transfer failed.
bool readSensorRegister(uint8_t reg, uint8_t *value) {
  Wire.beginTransmission(MAX30100_I2C_ADDRESS);
  Wire.write(reg);
  if (Wire.endTransmission(false) != 0) {
    return false;
  }
  if (Wire.requestFrom((uint8_t)MAX30100_I2C_ADDRESS, (uint8_t)1) != 1) {
    return false;
  }
  *value = Wire.read();
  return true;
}

// True only if the sensor answers and is still in SpO2 + heart rate mode.
bool isSensorRunning() {
  uint8_t mode;
  if (!readSensorRegister(MAX30100_REG_MODE_CONFIGURATION, &mode)) {
    return false;
  }
  return (mode & MAX30100_MODE_MASK) == MAX30100_MODE_SPO2_HR;
}

// -------------------- Arduino Setup --------------------
void setup() {
  Serial.begin(115200);
  Wire.begin();
  Wire.setClock(I2C_CLOCK_HZ);
  Wire.setWireTimeout(I2C_TIMEOUT_US, true);

  lcd.init();
  lcd.backlight();
  lcd.clear();  // once, at startup only
  for (uint8_t row = 0; row < LCD_ROWS; ++row) {
    memset(lcdRows[row], ' ', LCD_COLUMNS);
    lcdRows[row][LCD_COLUMNS] = '\0';
  }
  lcdShowMessage(F("Pulse Oximeter"), F("Initializing..."));

  // Startup splash. The sensor is not running yet, so no samples are lost.
  delay(2000);

  startSensorWithRetry();

  // No delay after this point: pox.update() must run as often as possible.
  lcdShowMessage(F("Place finger"), F("on sensor"));
  lastReportTime = millis();
}

// -------------------- Main Loop --------------------
void loop() {
  // This function must be called as often as possible.
  pox.update();

  uint32_t now = millis();
  if (now - lastReportTime < REPORTING_PERIOD_MS) {
    return;
  }

  // Fixed reporting grid without drift; resync after a long stall.
  lastReportTime += REPORTING_PERIOD_MS;
  if (now - lastReportTime >= REPORTING_PERIOD_MS) {
    lastReportTime = now;
  }

  if (Wire.getWireTimeoutFlag()) {
    Serial.println(F("Warning: I2C timeout, bus was reset."));
    Wire.clearWireTimeoutFlag();
  }

  if (!isSensorRunning()) {
    Serial.println(F("MAX30100 not responding or reset. Restarting sensor."));
    startSensorWithRetry();
    lcdShowMessage(F("Place finger"), F("on sensor"));
    lastReportTime = millis();
    return;
  }

  float heartRate = pox.getHeartRate();
  uint8_t spo2 = pox.getSpO2();
  bool fingerPrompt = !hasRecentBeat();

  if (fingerPrompt) {
    lcdShowMessage(F("Place finger"), F("on sensor"));
  } else {
    showMeasurement(heartRate, spo2);
  }
  printSerialMeasurement(heartRate, spo2, fingerPrompt);
}
