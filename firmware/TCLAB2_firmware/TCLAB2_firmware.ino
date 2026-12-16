/*
  TCLAB-2 ICARO - Firmware base (Arduino UNO R4 WiFi o UNO R3)

  Base: Jeffrey Kantor, Bill Tubbs, John Hedengren (2019)
        Modificado por Sergio Andres Castano Giraldo para TCLAB_CAE 2022
        Adaptado a la placa TCLAB-2 ICARO.

  NOMENCLATURA DE LA PLACA (la misma en todo el repositorio)
    Calentador 1  -> pin D3  (transistor Q2)   Sensor 1 -> A4   Corriente I1 -> A3
    Calentador 2  -> pin D5  (transistor Q1)   Sensor 2 -> A1   Corriente I2 -> A2
    Sensor 3 (temperatura ambiente)            -> A0
    LED de estado -> D9
  Cada sensor esta pegado al transistor de su calentador.

  Comandos por puerto serie, 115200 baudios, terminados en salto de linea
  (no distingue mayusculas):
    A         reinicio por software. Responde "Start"
    LED float LED de estado a float (0 a 100) durante 10 s
    P1 float  limite de PWM del calentador 1, 0 a P_MAX=130 (por defecto 100)
    P2 float  limite de PWM del calentador 2, 0 a P_MAX=130 (por defecto 100)
    Q1 float  calentador 1, 0 a 100 %
    Q2 float  calentador 2, 0 a 100 %
    R1 / R2   lee el valor actual de Q1 / Q2
    SCAN      T1 T2 T3 I1 I2 Q1 Q2 (un valor por linea)
    T1 T2 T3  temperaturas en C (sensor 1, sensor 2, sensor 3 ambiente)
    I1 I2     corriente en mA (tension sobre el shunt de 1 ohm)
    VER       version del firmware
    X         parar: ambos calentadores a 0

  CAMBIOS respecto al firmware original del profesor:
  - Pines con constantes A0..A5 (en el UNO R4 analogRead(0) NO es A0).
  - Pines y sensores segun la placa TCLAB-2 ICARO (ver tabla de arriba).
  - Sin analogReference(EXTERNAL): los LM35 se leen con la referencia de 5 V.
  - "if (~LM35)" corregido a "if (!LM35)".
  - Serial.begin() antes de esperar el puerto, con tiempo maximo.
  - Limite de PWM igual en los dos calentadores (el hardware es identico).
  - Corte de seguridad: si T1 o T2 superan T_CORTE durante mas de 0.5 s seguidos,
    se apagan los calentadores (el tiempo evita cortes por picos de ruido del PWM).
  - Este firmware NO tiene temporizador de seguridad: si el programa del PC se
    cierra de golpe con un calentador encendido, sigue encendido hasta recibir X.
*/

#include "Arduino.h"

// ----- tipo de placa -----
#if defined(ARDUINO_UNOR4_WIFI) || defined(ARDUINO_UNOWIFIR4)
  String boardType = "Arduino UNO R4 WiFi";
#elif defined(ARDUINO_UNOR4_MINIMA)
  String boardType = "Arduino UNO R4 Minima";
#elif defined(__AVR_ATmega328P__) || defined(__AVR_ATmega168__)
  String boardType = "Arduino Uno";
#else
  String boardType = "Unknown board";
#endif

// Se usan sensores LM35?
bool LM35 = true;

const bool DEBUG = false;

// ----- constantes -----
const String vers = "1.5.1";
const long baud = 115200;
const char sp = ' ';
const char nl = '\n';

// ----- pines (placa TCLAB-2 ICARO) -----
const int pinT1   = A4;        // sensor 1  (calentador 1)
const int pinT2   = A1;        // sensor 2  (calentador 2)
const int pinT3   = A0;        // sensor 3  (ambiente)
const int pinI1   = A3;        // corriente del calentador 1 (salida de U2B)
const int pinI2   = A2;        // corriente del calentador 2 (salida de U2A)
const int pinQ1   = 3;         // calentador 1 -> base de Q2 (TIP41C)
const int pinQ2   = 5;         // calentador 2 -> base de Q1 (TIP41C)
const int pinLED1 = 9;         // LED de estado

// Offset de calibracion en C. Dejalo en 0 y calibra comparando con un termometro.
const float OFFSET_C = 0.0;

// ----- limites de alarma (solo afectan el LED) -----
const int limT1   = 50;
const int limT2   = 50;

// ----- corte de seguridad -----
const float T_CORTE = 80.0;    // C: por encima de esto se apagan los calentadores
const unsigned long T_CORTE_MS = 500;   // ms seguidos por encima de T_CORTE antes de cortar
unsigned long tSobre = 0;      // instante en que empezo a superarse T_CORTE (0 = no)

// ----- niveles del LED -----
const int hiLED   =  60;
const int loLED   = hiLED/16;

// ----- variables globales -----
char Buffer[64];
int buffer_index = 0;
String cmd;
float val;
int ledStatus;
long ledTimeout = 0;
float LED = 100;
// CUIDADO con subir P1 / P2: la resistencia shunt de 1 ohm de cada canal disipa
// unos 0.44 W * (Q/100) * (P/255) (0.65 A a 12 V). Con P = 100 son <= 0.17 W; con
// P = 130 son 0.23 W (45 % de un shunt de 1/2 W); con P = 200 ya son 0.35 W y una
// resistencia de 1/4 W se quema.
// P_MAX es el maximo que aceptan los comandos P1/P2: 130 es seguro con shunts de
// 1/2 W. Sube P_MAX solo si tus shunts son de 1 W o mas (y recuerda que el TIP41C
// a PWM completo disipa ~7.5 W, mas de lo que soporta sin disipador).
const float P_MAX = 130.0;
float P1 = 100;                // limite de PWM calentador 1 (0 a P_MAX)
float P2 = 100;                // limite de PWM calentador 2 (0 a P_MAX)
float Q1 = 0;
float Q2 = 0;
int alarmStatus;
boolean newData = false;

int n = 20;                    // muestras por medicion

void readCommand() {
  while (Serial && (Serial.available() > 0) && (newData == false)) {
    int byte = Serial.read();
    if ((byte != '\r') && (byte != nl) && (buffer_index < 64)) {
      Buffer[buffer_index] = byte;
      buffer_index++;
    }
    else {
      newData = true;
    }
  }
}

void echoCommand() {
  if (newData) {
    Serial.write("Received Command: ");
    Serial.write(Buffer, buffer_index);
    Serial.write(nl);
    Serial.flush();
  }
}

// temperatura en C (promedio de n lecturas)
inline float readTemperature(int pin) {
  float degC = 0.;
  for (int i = 0; i < n; i++) {
    if (LM35)
      degC += float(analogRead(pin)) * 0.48828125 + OFFSET_C;   // 5000 mV/1024/10 mV por C
    else
      degC += float(analogRead(pin)) * 0.322265625 - 50.0;      // TMP36 a 3.3 V
  }
  return degC / n;
}

// corriente en mA (tension sobre el shunt de 1 ohm = mA)
inline float readCurrent(int pin) {
  float ImA = 0.;
  for (int i = 0; i < n; i++) {
    if (LM35)
      ImA += float(analogRead(pin)) * 5000.0 / 1023.0;
    else
      ImA += float(analogRead(pin)) * 3300.0 / 1023.0;
  }
  return ImA / n;
}

void parseCommand(void) {
  if (newData) {
    String read_ = String(Buffer);

    int idx = read_.indexOf(sp);
    cmd = read_.substring(0, idx);
    cmd.trim();
    cmd.toUpperCase();

    String data = read_.substring(idx + 1);
    data.trim();
    val = data.toFloat();

    memset(Buffer, 0, sizeof(Buffer));
    buffer_index = 0;
    newData = false;
  }
}

void sendResponse(String msg) {
  Serial.println(msg);
}

void dispatchCommand(void) {
  if (cmd == "A") {
    setHeater1(0);
    setHeater2(0);
    sendResponse("Start");
  }
  else if (cmd == "LED") {
    ledTimeout = millis() + 10000;
    LED = max(0, min(100, val));
    sendResponse(String(LED));
  }
  else if (cmd == "P1") {
    P1 = max(0, min(P_MAX, val));
    sendResponse(String(P1));
  }
  else if (cmd == "P2") {
    P2 = max(0, min(P_MAX, val));
    sendResponse(String(P2));
  }
  else if (cmd == "Q1") {
    setHeater1(val);
    sendResponse(String(Q1));
  }
  else if (cmd == "Q2") {
    setHeater2(val);
    sendResponse(String(Q2));
  }
  else if (cmd == "R1") {
    sendResponse(String(Q1));
  }
  else if (cmd == "R2") {
    sendResponse(String(Q2));
  }
  else if (cmd == "SCAN") {
    sendResponse(String(readTemperature(pinT1)));
    sendResponse(String(readTemperature(pinT2)));
    sendResponse(String(readTemperature(pinT3)));
    sendResponse(String(readCurrent(pinI1)));
    sendResponse(String(readCurrent(pinI2)));
    sendResponse(String(Q1));
    sendResponse(String(Q2));
  }
  else if (cmd == "T1") {
    sendResponse(String(readTemperature(pinT1)));
  }
  else if (cmd == "T2") {
    sendResponse(String(readTemperature(pinT2)));
  }
  else if (cmd == "T3") {
    sendResponse(String(readTemperature(pinT3)));
  }
  else if (cmd == "I1") {
    sendResponse(String(readCurrent(pinI1)));
  }
  else if (cmd == "I2") {
    sendResponse(String(readCurrent(pinI2)));
  }
  else if (cmd == "VER") {
    sendResponse("TCLab Firmware " + vers + " " + boardType);
  }
  else if (cmd == "X") {
    setHeater1(0);
    setHeater2(0);
    sendResponse("Stop");
  }
  else if (cmd.length() > 0) {
    setHeater1(0);
    setHeater2(0);
    sendResponse(cmd);
  }
  Serial.flush();
  cmd = "";
}

void checkAlarm(void) {
  float t1 = readTemperature(pinT1);
  float t2 = readTemperature(pinT2);
  if ((t1 > T_CORTE) or (t2 > T_CORTE)) {
    if (tSobre == 0) tSobre = millis() | 1;
    if (millis() - tSobre >= T_CORTE_MS) {
      setHeater1(0);               // corte de seguridad
      setHeater2(0);
    }
  }
  else {
    tSobre = 0;
  }
  if ((t1 > limT1) or (t2 > limT2)) {
    alarmStatus = 1;
  }
  else {
    alarmStatus = 0;
  }
}

void updateStatus(void) {
  ledStatus = 1;
  if ((Q1 > 0) or (Q2 > 0)) {
    ledStatus = 2;
  }
  if (alarmStatus > 0) {
    ledStatus += 2;
  }
  if (millis() < ledTimeout) {
    analogWrite(pinLED1, LED);
  }
  else {
    switch (ledStatus) {
      case 1:
        analogWrite(pinLED1, loLED);
        break;
      case 2:
        analogWrite(pinLED1, hiLED);
        break;
      case 3:
        if ((millis() % 2000) > 1000) {
          analogWrite(pinLED1, loLED);
        } else {
          analogWrite(pinLED1, loLED/4);
        }
        break;
      case 4:
        if ((millis() % 2000) > 1000) {
          analogWrite(pinLED1, hiLED);
        } else {
          analogWrite(pinLED1, loLED);
        }
        break;
    }
  }
}

void setHeater1(float qval) {
  Q1 = max(0., min(qval, 100.));
  analogWrite(pinQ1, (Q1*P1)/100);
}

void setHeater2(float qval) {
  Q2 = max(0., min(qval, 100.));
  analogWrite(pinQ2, (Q2*P2)/100);
}

void setup() {
#if defined(ARDUINO_UNOR4_WIFI) || defined(ARDUINO_UNOWIFIR4) || defined(ARDUINO_UNOR4_MINIMA)
  analogReadResolution(10);          // fija 10 bits (0-1023); el UNO R3 ya lo hace por defecto
#endif
  Serial.begin(baud);
  unsigned long t0 = millis();
  while (!Serial && (millis() - t0 < 3000)) {
    ;                                // espera el puerto, maximo 3 s
  }
  Serial.flush();
  setHeater1(0);
  setHeater2(0);
  ledTimeout = millis() + 1000;
}

void loop() {
  readCommand();
  if (DEBUG) echoCommand();
  parseCommand();
  dispatchCommand();
  checkAlarm();
  updateStatus();
}
