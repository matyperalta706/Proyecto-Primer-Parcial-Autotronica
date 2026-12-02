/*
 * Proyecto: Sistema de Control Ambiental y Climatización Automotriz
 * Sensores: BME280 (Temp, Humedad, Presión) + Encoder Rotatorio
 * Materia: Autotrónica - UPS
 */

#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>
#include <LiquidCrystal.h>

// Inicialización LCD (RS, E, D4, D5, D6, D7)
LiquidCrystal lcd(12, 11, 10, 9, 7, 6);

// Objeto para el sensor BME280
Adafruit_BME280 bme;

// Pines del Encoder Rotatorio
const int pinCLK = 2;  // Canal A (Interrupción 0)
const int pinDT  = 3;  // Canal B
const int pinSW  = 4;  // Pulsador del encoder

// Pin del actuador (Simula relé de ventilador / A/C)
const int pinActuador = 8;

// Variables de control (volatile porque se modifican en interrupción)
volatile float tempObjetivo = 22.0; // Temperatura deseada inicial (°C)
volatile bool cambioEncoder = false;

int modoPantalla = 0;       // 0: Temp y Setpoint | 1: Presión y Humedad
bool sistemaActivo = true;  // Estado del control automático
unsigned long ultimoPulso = 0;

void setup() {
  Serial.begin(9600);
  
  // Configuración de pines del Encoder y Actuador
  pinMode(pinCLK, INPUT_PULLUP);
  pinMode(pinDT, INPUT_PULLUP);
  pinMode(pinSW, INPUT_PULLUP);
  pinMode(pinActuador, OUTPUT);

  // Interrupción por flanco de bajada en el canal A del encoder
  attachInterrupt(digitalPinToInterrupt(pinCLK), leerEncoder, FALLING);

  // Inicializar LCD 16x2
  lcd.begin(16, 2);
  lcd.print("AUTOTRONICA UPS");
  lcd.setCursor(0, 1);
  lcd.print("Iniciando...");
  delay(1000);

  // Inicializar BME280 (Direcciones típicas: 0x76 o 0x77)
  if (!bme.begin(0x76)) {
    if (!bme.begin(0x77)) {
      lcd.clear();
      lcd.print("Error BME280!");
      while (1); // Detiene si no detecta el sensor
    }
  }
  lcd.clear();
}

void loop() {
  // 1. Lectura de variables físicas del BME280
  float temperatura = bme.readTemperature();
  float humedad = bme.readHumidity();
  float presion = bme.readPressure() / 100.0F; // Conversión de Pa a hPa

  // 2. Lectura del pulsador del Encoder (con antirrebote de 250 ms)
  if (digitalRead(pinSW) == LOW) {
    if (millis() - ultimoPulso > 250) {
      modoPantalla = !modoPantalla; // Alterna entre pantalla 0 y pantalla 1
      lcd.clear();
      ultimoPulso = millis();
    }
  }

  // 3. Lógica de control del actuador (Histéresis simple)
  if (temperatura > tempObjetivo) {
    digitalWrite(pinActuador, HIGH); // Enciende enfriamiento/ventilador
  } else {
    digitalWrite(pinActuador, LOW);  // Apaga enfriamiento
  }

  // 4. Actualización de la pantalla LCD
  if (modoPantalla == 0) {
    lcd.setCursor(0, 0);
    lcd.print("T.Cab:");
    lcd.print(temperatura, 1);
    lcd.print((char)223); // Símbolo de grado
    lcd.print("C ");

    lcd.setCursor(0, 1);
    lcd.print("Set:");
    lcd.print(tempObjetivo, 1);
    lcd.print("C ");
    lcd.print(temperatura > tempObjetivo ? "[A/C ON]" : "[OFF]   ");
  } else {
    lcd.setCursor(0, 0);
    lcd.print("Pres:");
    lcd.print(presion, 1);
    lcd.print(" hPa");

    lcd.setCursor(0, 1);
    lcd.print("Hum: ");
    lcd.print(humedad, 1);
    lcd.print(" %   ");
  }

  // 5. Envío por monitor serial para gráficas/evidencia
  Serial.print("Temp: "); Serial.print(temperatura);
  Serial.print(" C | Set: "); Serial.print(tempObjetivo);
  Serial.print(" C | Pres: "); Serial.print(presion);
  Serial.print(" hPa | Hum: "); Serial.print(humedad);
  Serial.println(" %");

  delay(200);
}

// Rutina de servicio de interrupción (ISR) para el Encoder Rotatorio
void leerEncoder() {
  // Si DT es distinto de CLK, gira en sentido horario (aumenta)
  if (digitalRead(pinDT) != digitalRead(pinCLK)) {
    tempObjetivo += 0.5;
  } else {
    tempObjetivo -= 0.5;
  }

  // Limitar rango automotriz lógico (16°C a 30°C)
  if (tempObjetivo > 30.0) tempObjetivo = 30.0;
  if (tempObjetivo < 16.0) tempObjetivo = 16.0;
}