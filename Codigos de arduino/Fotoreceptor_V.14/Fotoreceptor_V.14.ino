// ========== LIBRARIES ==========
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <math.h>
#include <Adafruit_AS7341.h>

// ========== PINS ==========
#define BOTON_A     6
#define BOTON_B     8
#define TRANSISTOR  7
#define SENSOR      5
#define ldrPin      A3
#define ledPin      13

// ========== OBJECTS ==========
DHT dht(SENSOR, DHT22);
Adafruit_AS7341 as7341;

// ========== VARIABLES ==========
const float V_IN = 4.3;
const float R_FIJA_LDR = 10000.0;

float I0[8] = {0}, I[8] = {0}, A[8] = {0}, T[8] = {0};

float lux = 0;
int TEMPERATURA = 0, HUMEDAD = 0;
int estado = 0;

bool lastButtonState = HIGH, botonLargo = false;
unsigned long botonPresionadoTiempo = 0;
int medicionID = 1;

const char* canales[8] = {
  "F1 (405-425nm)", "F2 (435-455nm)", "F3 (470-490nm)", "F4 (505-525nm)",
  "F5 (545-565nm)", "F6 (580-600nm)", "F7 (620-640nm)", "F8 (670-690nm)"
};
const int lambda[8] = {415, 445, 480, 515, 555, 590, 630, 680};

// ========== HELPER FUNCTIONS ==========
float calcularVoltaje(int raw) { return raw * (V_IN / 1023.0); }

float calcularResistenciaLDR(float Vout) {
  if (Vout <= 0.01) return 1e6;
  return R_FIJA_LDR * ((V_IN - Vout) / Vout);
}

float calcularLux(float resistencia) {
  return 500 / pow(resistencia / 1000.0, 1.25);
}

void leerCanales(float* destino) {
  uint16_t readings[12];
  if (!as7341.readAllChannels(readings)) {
    Serial.println("Error reading AS7341");
    return;
  }
  int indices[8] = {0, 1, 2, 3, 6, 7, 8, 9};
  for (int i = 0; i < 8; i++) destino[i] = readings[indices[i]];
}

void calcularAbsorbanciaYTransmitancia() {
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

void mostrarTablaZeros() {
  Serial.println("\n========================= ZEROS =========================");
  Serial.print("Lux: "); Serial.print(lux, 1);
  Serial.print(" | Temp: "); Serial.print(TEMPERATURA); Serial.print(" C");
  Serial.print(" | Humidity: "); Serial.print(HUMEDAD); Serial.println(" %\n");

  Serial.println("Channel\t\tWavelength(nm)\t\t        I0");
  for (int i = 0; i < 8; i++) {
    Serial.print(canales[i]); Serial.print("\t\t");
    Serial.print(lambda[i]); Serial.print("\t\t\t");
    Serial.println(I0[i], 0);
  }
  Serial.println("==========================================================\n");
}

void mostrarTablaMedicion() {
  unsigned long t = millis() / 1000;
  int h = (t / 3600) % 24, m = (t / 60) % 60, s = t % 60;

  Serial.println("\n=================== MEASUREMENT ===================");
  Serial.print("Measurement #: "); Serial.println(medicionID);
  Serial.print("Time: ");
  if (h < 10) Serial.print("0"); Serial.print(h); Serial.print(":");
  if (m < 10) Serial.print("0"); Serial.print(m); Serial.print(":");
  if (s < 10) Serial.print("0"); Serial.println(s);

  Serial.print("Lux: "); Serial.print(lux, 1);
  Serial.print(" | Temp: "); Serial.print(TEMPERATURA); Serial.print(" C");
  Serial.print(" | Humidity: "); Serial.print(HUMEDAD); Serial.println(" %\n");

  Serial.println("Channel\t\tWavelength(nm)\tI0\tI\tAbsorbance\tTransmittance(%)");
  for (int i = 0; i < 8; i++) {
    Serial.print(canales[i]); Serial.print("\t");
    Serial.print(lambda[i]); Serial.print("\t\t");
    Serial.print(I0[i], 0); Serial.print("\t");
    Serial.print(I[i], 0); Serial.print("\t");
    Serial.print(A[i], 4); Serial.print("\t\t");
    Serial.println(T[i], 2);
  }
  Serial.println("===========================================================\n");
}

void mostrarReset() {
  Serial.println("\n====================== RESET ======================");
  Serial.println("Values cleared. New cycle ready.");
  Serial.println("====================================================\n");
}

void serialPresentation() {
  Serial.println("\n\n****************************************************");
  Serial.println("*                 Spectro V2.0                     *");
  Serial.println("*         Ares and Espoleta Technology              *");
  Serial.println("****************************************************");
  Serial.println("*  System Ready. Press Button A to Start Measuring *");
  Serial.println("****************************************************\n\n");
}

// ========== NEW FUNCTION: CSV EXPORT ==========
void exportarCSV() {
  static bool encabezadoCSV = false;

  if (!encabezadoCSV) {
    Serial.println("#CSV,Time,MeasurementID,Channel,Wavelength(nm),I0,I,Absorbance,Transmittance(%)");
    encabezadoCSV = true;
  }

  unsigned long t = millis() / 1000;
  int h = (t / 3600) % 24, m = (t / 60) % 60, s = t % 60;
  char tiempo[10];
  sprintf(tiempo, "%02d:%02d:%02d", h, m, s);

  for (int i = 0; i < 8; i++) {
    Serial.print("#CSV,");
    Serial.print(tiempo); Serial.print(",");
    Serial.print(medicionID); Serial.print(",");
    Serial.print(canales[i]); Serial.print(",");
    Serial.print(lambda[i]); Serial.print(",");
    Serial.print(I0[i], 0); Serial.print(",");
    Serial.print(I[i], 0); Serial.print(",");
    Serial.print(A[i], 4); Serial.print(",");
    Serial.println(T[i], 2);
  }
}

void exportarCSVReset() {
  unsigned long t = millis() / 1000;
  int h = (t / 3600) % 24, m = (t / 60) % 60, s = t % 60;
  char tiempo[10];
  sprintf(tiempo, "%02d:%02d:%02d", h, m, s);

  Serial.print("#CSV,");
  Serial.print(tiempo); Serial.println(",RESET");
}

// ========== SETUP ==========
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

// ========== LOOP ==========
void loop() {
  int rawLDR = analogRead(ldrPin);
  float voltaje = calcularVoltaje(rawLDR);
  float resistencia = calcularResistenciaLDR(voltaje);
  lux = calcularLux(resistencia);
  digitalWrite(ledPin, (rawLDR < 500) ? HIGH : LOW);

  TEMPERATURA = dht.readTemperature();
  HUMEDAD = dht.readHumidity();

  bool botonActual = digitalRead(BOTON_A);
  unsigned long tActual = millis();

  if (botonActual == LOW) {
    if (lastButtonState == HIGH) {
      botonPresionadoTiempo = tActual;
      botonLargo = false;
    } else {
      if ((tActual - botonPresionadoTiempo >= 2000) && !botonLargo) {
        botonLargo = true;
        estado = 0;
        for (int i = 0; i < 8; i++) { I0[i] = 0; I[i] = 0; A[i] = 0; T[i] = 0; }
        mostrarReset();
        exportarCSVReset();
        medicionID = 1;
      } else if (estado == 1) {
        digitalWrite(TRANSISTOR, HIGH); delay(500);
        leerCanales(I);
        digitalWrite(TRANSISTOR, LOW);
        calcularAbsorbanciaYTransmitancia();
        mostrarTablaMedicion();
        exportarCSV();
        medicionID++;
      }
    }
  } else if (lastButtonState == LOW) {
    if ((tActual - botonPresionadoTiempo < 2000) && !botonLargo) {
      if (estado == 0) {
        digitalWrite(TRANSISTOR, HIGH); delay(500);
        leerCanales(I0);
        digitalWrite(TRANSISTOR, LOW);
        estado = 1;
        mostrarTablaZeros();
      }
    }
  }

  lastButtonState = botonActual;
  delay(200);
}
