/*
  TCLAB-2 ICARO - Prueba 3: lectura continua por serial (Arduino UNO R4 WiFi o UNO R3)

  Cada 1 s envia por el puerto serie una linea CSV:
      D,ms,T1,T2,T3,I1,I2,Q1,Q2
    T1 = sensor 1 (A4, calentador 1)   T2 = sensor 2 (A1, calentador 2)
    T3 = sensor 3 (A0, ambiente)       [temperaturas en C]
    I1 = corriente del calentador 1 (shunt de A3)   I2 = calentador 2 (A2)   [mA]
         (corriente MIENTRAS el transistor conduce; el promedio es esa
          corriente por el ciclo util, y el programa de Python lo calcula)
    Q1, Q2 = potencia aplicada, 0 a 100 %

  Recibe comandos de una linea (terminada en salto de linea):
      Q1 x    calentador 1 (D3) al x %, de 0 a 100
      Q2 x    calentador 2 (D5) al x %, de 0 a 100
      X       apaga los dos calentadores

  IMPORTANTE: 100 % equivale a un PWM de 130 sobre 255 (PWM_MAX), el maximo
  seguro con shunts de 1/2 W. Ver el README del repositorio.

  Seguridad:
   - Si el sensor 1 o el 2 pasan de 80 C en 3 revisiones seguidas (~0.6 s), apaga
     los dos calentadores (un solo pico de ruido no corta).
   - Si pasan 5 s sin recibir ningun comando, los apaga (el programa de Python
     reenvia los comandos cada segundo). Asi un cierre brusco del PC no deja un
     calentador encendido.
*/

// ----- pines (placa TCLAB-2 ICARO) -----
const int pinQ[2] = {3, 5};              // calentador 1 -> D3, calentador 2 -> D5
const int pinI[2] = {A3, A2};            // corriente calentador 1 / calentador 2
const int pinT[3] = {A4, A1, A0};        // sensor 1, sensor 2, sensor 3 (ambiente)

// ----- parametros -----
const int   PWM_MAX = 130;               // PWM (de 255) que corresponde al 100 %
const float T_CORTE = 80.0;              // C: por encima se apagan los calentadores
const unsigned long T_WATCHDOG_MS = 5000;
const unsigned long PERIODO_MS    = 1000;   // cada cuanto se envia una linea de datos
const unsigned long PERIODO_SEG_MS = 200;   // cada cuanto se revisa la temperatura

float Q[2] = {0, 0};                     // % aplicado a cada calentador
String linea = "";
unsigned long tUltCmd = 0;
unsigned long tUltEnvio = 0;
unsigned long tUltSeg = 0;
int cuentaCorte = 0;

float leerTemp(int pin) {                // promedio de 20 lecturas, LM35 a 5 V
  float s = 0;
  for (int i = 0; i < 20; i++) s += analogRead(pin) * 0.48828125;   // 5000 mV/1024/10 mV por C
  return s / 20.0;
}

// Corriente en conduccion: el PWM enciende y apaga el transistor, asi que se toma
// el maximo de varias lecturas para quedarse con el valor de cuando conduce.
float leerICond(int pin) {
  int m = 0;
  for (int i = 0; i < 100; i++) {
    int v = analogRead(pin);
    if (v > m) m = v;
  }
  return m * 5000.0 / 1023.0;            // mV sobre el shunt de 1 ohm = mA
}

void aplicar(int h) {
  analogWrite(pinQ[h], (int)(Q[h] * PWM_MAX / 100.0 + 0.5));
}

void setQ(int h, float q) {
  Q[h] = max(0.0f, min(100.0f, q));
  aplicar(h);
}

void apagar() {
  Q[0] = 0;
  Q[1] = 0;
  aplicar(0);
  aplicar(1);
}

void procesarComando(String c) {
  c.trim();
  c.toUpperCase();
  if (c.length() == 0) return;
  tUltCmd = millis();
  if (c == "X") {
    apagar();
  } else if (c.startsWith("Q1")) {
    setQ(0, c.substring(2).toFloat());
  } else if (c.startsWith("Q2")) {
    setQ(1, c.substring(2).toFloat());
  } else {
    apagar();                            // comando desconocido: por seguridad, apagar
    Serial.print("Comando no valido: ");
    Serial.println(c);
  }
}

void leerSerial() {
  while (Serial.available() > 0) {
    char ch = Serial.read();
    if (ch == '\n') {
      procesarComando(linea);
      linea = "";
    } else if (ch != '\r') {
      if (linea.length() < 40) linea += ch;
    }
  }
}

void seguridad() {
  float t1 = leerTemp(pinT[0]);
  float t2 = leerTemp(pinT[1]);
  if ((t1 > T_CORTE) || (t2 > T_CORTE)) cuentaCorte++; else cuentaCorte = 0;
  if (cuentaCorte >= 3) {
    apagar();
    cuentaCorte = 0;
    Serial.println("CORTE: temperatura maxima superada, calentadores apagados.");
  }
  if (((Q[0] > 0) || (Q[1] > 0)) && (millis() - tUltCmd > T_WATCHDOG_MS)) {
    apagar();
    Serial.println("WATCHDOG: sin comandos, calentadores apagados.");
  }
}

void enviarDatos() {
  Serial.print("D,");
  Serial.print(millis());
  for (int i = 0; i < 3; i++) {
    Serial.print(",");
    Serial.print(leerTemp(pinT[i]), 2);
  }
  for (int i = 0; i < 2; i++) {
    Serial.print(",");
    Serial.print(leerICond(pinI[i]), 0);
  }
  for (int i = 0; i < 2; i++) {
    Serial.print(",");
    Serial.print(Q[i], 1);
  }
  Serial.println();
}

void setup() {
#if defined(ARDUINO_UNOR4_WIFI) || defined(ARDUINO_UNOWIFIR4) || defined(ARDUINO_UNOR4_MINIMA)
  analogReadResolution(10);              // fija 10 bits (0-1023); el UNO R3 ya lo hace
#endif
  pinMode(pinQ[0], OUTPUT);
  pinMode(pinQ[1], OUTPUT);
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) {}
  apagar();
  tUltCmd = millis();
  Serial.println("TCLAB-2 verificacion completa. 100 % = PWM 130. Comandos: Q1 x, Q2 x, X");
}

void loop() {
  leerSerial();
  if (millis() - tUltSeg >= PERIODO_SEG_MS) {
    tUltSeg = millis();
    seguridad();
  }
  if (millis() - tUltEnvio >= PERIODO_MS) {
    tUltEnvio = millis();
    enviarDatos();
  }
}
