// ========================================================
//   SPECTRO V1.1 - Optimized Version
//   Functionality identical to the original, but:
//   - Modular and clean code
//   - Clear and precise comments
//   - Less repetition
// ========================================================

// ---------- LIBRARIES ----------
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <math.h>
#include <Adafruit_AS7341.h>

// ---------- PINS ----------
#define BOTON_A     6
#define BOTON_B     8
#define TRANSISTOR  7
#define SENSOR      5
#define ldrPin      A3
#define ledPin      13

// ---------- OBJECTS ----------
DHT dht(SENSOR, DHT22);
Adafruit_AS7341 as7341;

// ---------- CONSTANTS ----------
const float V_IN       = 4.3;
const float R_FIJA_LDR = 10000.0;
const char* channels[8] = {
  "F1 (405-425nm)", "F2 (435-455nm)", "F3 (470-490nm)", "F4 (505-525nm)",
  "F5 (545-565nm)", "F6 (580-600nm)", "F7 (620-640nm)", "F8 (670-690nm)"
};
const int lambda[8] = {415, 445, 480, 515, 555, 590, 630, 680};

// ---------- VARIABLES ----------
float I0[8] = {0}, I[8] = {0}, A[8] = {0}, T[8] = {0};
float lux = 0;
int TEMPERATURE = 0, HUMIDITY = 0;
int state = 0;
bool lastButtonState = HIGH, longPress = false;
unsigned long buttonPressTime = 0;
int measurementID = 1;
bool csvHeader = false;

// ========================================================
//                   HELPER FUNCTIONS
// ========================================================

// Returns current time formatted as HH:MM:SS
String getTime() {
  unsigned long t = millis() / 1000;
  int h = (t / 3600) % 24, m = (t / 60) % 60, s = t % 60;
  char timeStr[10];
  sprintf(timeStr, "%02d:%02d:%02d", h, m, s);
  return String(timeStr);
}

// Converts ADC reading to voltage
float calculateVoltage(int raw) {
  return raw * (V_IN / 1023.0);
}

// Calculates LDR resistance
float calculateLDRResistance(float Vout) {
  if (Vout <= 0.01) return 1e6; 
  return R_FIJA_LDR * ((V_IN - Vout) / Vout);
}

// Calculates lux from resistance
float calculateLux(float resistance) {
  return 500 / pow(resistance / 1000.0, 1.25);
}

// Reads the 8 relevant channels from AS7341
void readChannels(float* dest) {
  uint16_t readings[12];
  if (!as7341.readAllChannels(readings)) {
    Serial.println("⚠️ Error reading AS7341");
    return;
  }
  int indices[8] = {0, 1, 2, 3, 6, 7, 8, 9};
  for (int i = 0; i < 8; i++) dest[i] = readings[indices[i]];
}

// Calculates absorbance and transmittance
void calculateAbsAndTrans() {
  for (int i = 0; i < 8; i++) {
    if (I0[i] > 0 && I[i] > 0) {
      A[i] = log10(I0[i] / I[i]);
      T[i] = (I[i] / I0[i]) * 100.0;
    } else {
      A[i] = 0;
      T[i] = 0;
    }
  }
}

// ========================================================
//                   SERIAL DISPLAY FUNCTIONS
// ========================================================

void showZerosTable() {
  Serial.println("\n========================= ZEROS =========================");
  Serial.print("Lux: %.1f | Temp: %d C | Humidity: %d %%\n\n", lux, TEMPERATURE, HUMIDITY);
  Serial.println("Channel\t\tWavelength(nm)\tI0");
  for (int i = 0; i < 8; i++) {
    Serial.print("%s\t\t%d\t\t\t%.0f\n", channels[i], lambda[i], I0[i]);
  }
  Serial.println("==========================================================\n");
}

void showMeasurementTable() {
  Serial.println("\n=================== MEASUREMENT ===================");
  Serial.print("Measurement #: %d\n", measurementID);
  Serial.print("Time: %s\n", getTime().c_str());
  Serial.print("Lux: %.1f | Temp: %d C | Humidity: %d %%\n\n", lux, TEMPERATURE, HUMIDITY);
  Serial.println("Channel\t\tWavelength(nm)\tI0\tI\tAbsorbance\tTransmittance(%)");
  for (int i = 0; i < 8; i++) {
    Serial.print("%s\t%d\t\t%.0f\t%.0f\t%.4f\t\t%.2f\n",
                  channels[i], lambda[i], I0[i], I[i], A[i], T[i]);
  }
  Serial.println("===========================================================\n");
}

void showReset() {
  Serial.println("\n====================== RESET ======================");
  Serial.println("Values cleared. New cycle ready.");
  Serial.println("====================================================\n");
}

void serialPresentation() {
  Serial.println("\n\n****************************************************");
  Serial.println("* Spectro V1.1 - Optimized Version                 *");
  Serial.println("* Ares and Espoleta Technology                     *");
  Serial.println("****************************************************");
  Serial.println("* System Ready. Press Button A to Start Measuring  *");
  Serial.println("****************************************************\n\n");
}

// ========================================================
//                   CSV FUNCTIONS
// ========================================================

void exportCSV() {
  if (!csvHeader) {
    Serial.println("#CSV,Time,MeasurementID,Channel,Wavelength(nm),I0,I,Absorbance,Transmittance(%)");
    csvHeader = true;
  }
  for (int i = 0; i < 8; i++) {
    Serial.print("#CSV,%s,%d,%s,%d,%.0f,%.0f,%.4f,%.2f\n",
                  getTime().c_str(), measurementID, channels[i], lambda[i],
                  I0[i], I[i], A[i], T[i]);
  }
}

void exportCSVReset() {
  Serial.print("#CSV,%s,RESET\n", getTime().c_str());
}

// ========================================================
//                   SETUP
// ========================================================

void setup() {
  pinMode(BOTON_A, INPUT_PULLUP);
  pinMode(BOTON_B, INPUT_PULLUP);
  pinMode(TRANSISTOR, OUTPUT);
  pinMode(ledPin, OUTPUT);

  Serial.begin(115200);
  Wire.begin();
  dht.begin();

  if (!as7341.begin(0x39)) {
    Serial.println("AS7341 not found at 0x39");
    while (1);
  }

  as7341.setATIME(100);
  as7341.setASTEP(999);
  as7341.setGain(AS7341_GAIN_256X);
  delay(500);

  serialPresentation();
}

// ========================================================
//                   MAIN LOOP
// ========================================================

void loop() {
  // LDR and Lux
  int rawLDR = analogRead(ldrPin);
  float voltage = calculateVoltage(rawLDR);
  float resistance = calculateLDRResistance(voltage);
  lux = calculateLux(resistance);

  // Turn on LED if low light
  digitalWrite(ledPin, (rawLDR < 500) ? HIGH : LOW);

  // Temperature and humidity
  TEMPERATURE = dht.readTemperature();
  HUMIDITY = dht.readHumidity();

  // Button handling
  bool buttonNow = digitalRead(BOTON_A);
  unsigned long tNow = millis();

  if (buttonNow == LOW) {
    if (lastButtonState == HIGH) {
      buttonPressTime = tNow;
      longPress = false;
    } else {
      // Long press -> Reset
      if ((tNow - buttonPressTime >= 2000) && !longPress) {
        longPress = true;
        state = 0;
        memset(I0, 0, sizeof(I0));
        memset(I, 0, sizeof(I));
        memset(A, 0, sizeof(A));
        memset(T, 0, sizeof(T));
        showReset();
        exportCSVReset();
        measurementID = 1;
      }
      // Short press in measurement mode -> measure sample
      else if (state == 1) {
        digitalWrite(TRANSISTOR, HIGH);
        delay(500);
        readChannels(I);
        digitalWrite(TRANSISTOR, LOW);
        calculateAbsAndTrans();
        showMeasurementTable();
        exportCSV();
        measurementID++;
      }
    }
  }
  else if (lastButtonState == LOW) {
    // Short press in idle mode -> calibrate (Zero)
    if ((tNow - buttonPressTime < 2000) && !longPress) {
      if (state == 0) {
        digitalWrite(TRANSISTOR, HIGH);
        delay(500);
        readChannels(I0);
        digitalWrite(TRANSISTOR, LOW);
        state = 1;
        showZerosTable();
      }
    }
  }

  lastButtonState = buttonNow;
  delay(200);
}
