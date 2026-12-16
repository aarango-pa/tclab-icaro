/*
  TCLAB-2 ICARO - Prueba 1: verificar calentadores, LEDs y corrientes
  Arduino UNO R4 WiFi o UNO R3.

  Calentador 1 -> pin D3 (LED D2, transistor Q2, corriente I1 = A3)
  Calentador 2 -> pin D5 (LED D1, transistor Q1, corriente I2 = A2)
  Sensor 1 = A4, sensor 2 = A1, sensor 3 (ambiente) = A0

  Abre el Monitor Serie a 115200 con "Nueva linea" y envia una letra:
    a  -> calentador 1 (D3) al 100 %, 4 s   [SOLO CON LOS 12 V DESCONECTADOS]
    b  -> calentador 1 (D3) con PWM 39 %, 4 s
    c  -> calentador 2 (D5) al 100 %, 4 s   [SOLO CON LOS 12 V DESCONECTADOS]
    d  -> calentador 2 (D5) con PWM 39 %, 4 s
    0  -> apaga todo
    s  -> lee una vez corrientes y temperaturas

  a y c sirven para medir 5 V en el pin D3 o D5 y mirar su LED SIN energia en
  los calentadores. Con 12 V conectados, el 100 % hace pasar ~0.65 A fijos por el
  shunt de 1 ohm (~0.43 W) y una resistencia de 1/4 W se quema. Por eso, si con a
  o c ve mas de 300 mA, el sketch se apaga solo.
  Con 12 V conectados usa b y d. Cada encendido se apaga solo a los 4 s.

  Como leer el resultado:
   - El LED se prende y I = 0 mA con 12 V conectados: el pin funciona, pero el
     transistor no conduce (revisa los 12 V, R2/R6, la soldadura del TIP41C).
   - El LED no se prende: revisa la polaridad del LED (el catodo va al pad
     cuadrado), su resistencia de 470 ohm y que el pin del Arduino haga contacto.
   - I mayor de 100 mA: el calentador funciona.
*/

const int pinQ1 = 3;            // calentador 1
const int pinQ2 = 5;            // calentador 2
const int pinI1 = A3;
const int pinI2 = A2;
const int pinT[3] = {A4, A1, A0};
const char* nomT[3] = {"sensor 1 (A4)", "sensor 2 (A1)", "sensor 3 (A0)"};

const unsigned long DURACION_MS = 4000;

int activo = 0;                 // 0 = nada, 1 = calentador 1, 2 = calentador 2
bool pleno = false;             // true si el encendido actual es al 100 % (a o c)
unsigned long tFin = 0;
unsigned long tUltimo = 0;

float leerTemp(int pin) {
  float s = 0;
  for (int i = 0; i < 20; i++) s += analogRead(pin) * 0.48828125;   // 5000 mV/1024/10 mV por C
  return s / 20.0;
}

float leerI(int pin) {
  float s = 0;
  for (int i = 0; i < 20; i++) s += analogRead(pin) * 5000.0 / 1023.0;
  return s / 20.0;
}

void apagar() {
  analogWrite(pinQ1, 0);
  analogWrite(pinQ2, 0);
  activo = 0;
}

void estado() {
  Serial.print("I1="); Serial.print(leerI(pinI1), 0);
  Serial.print(" mA   I2="); Serial.print(leerI(pinI2), 0);
  Serial.println(" mA");
  for (int i = 0; i < 3; i++) {
    Serial.print("   "); Serial.print(nomT[i]); Serial.print(" = ");
    Serial.print(leerTemp(pinT[i]), 2); Serial.println(" C");
  }
}

void encender(int h, int valor, const char* texto) {
  apagar();
  Serial.print("-> "); Serial.println(texto);
  analogWrite(h == 1 ? pinQ1 : pinQ2, valor);
  activo = h;
  pleno = (valor == 255);
  tFin = millis() + DURACION_MS;
  tUltimo = 0;
}

void setup() {
#if defined(ARDUINO_UNOR4_WIFI) || defined(ARDUINO_UNOWIFIR4) || defined(ARDUINO_UNOR4_MINIMA)
  analogReadResolution(10);
#endif
  pinMode(pinQ1, OUTPUT);
  pinMode(pinQ2, OUTPUT);
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) {}
  apagar();
  Serial.println("TCLAB-2 - verificar calentadores. Comandos: a b c d 0 s");
  Serial.println("a: calentador 1 (D3) 100%   b: calentador 1 PWM 39%");
  Serial.println("c: calentador 2 (D5) 100%   d: calentador 2 PWM 39%");
  Serial.println("OJO: a y c solo con los 12 V DESCONECTADOS (queman el shunt de 1 ohm).");
  estado();
}

void loop() {
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == '\r' || c == '\n' || c == ' ') continue;
    switch (c) {
      case 'a': encender(1, 255, "Calentador 1 (D3) al 100 % (solo con 12 V desconectados): mide 5 V en D3 y mira su LED"); break;
      case 'b': encender(1, 100, "Calentador 1 (D3) con PWM 39 %"); break;
      case 'c': encender(2, 255, "Calentador 2 (D5) al 100 % (solo con 12 V desconectados): mide 5 V en D5 y mira su LED"); break;
      case 'd': encender(2, 100, "Calentador 2 (D5) con PWM 39 %"); break;
      case '0': apagar(); Serial.println("Todo apagado."); break;
      case 's': estado(); break;
      default:  Serial.println("Comando no valido. Usa: a b c d 0 s"); break;
    }
  }

  if (activo != 0 && pleno) {
    // proteccion del shunt: al 100 % con 12 V conectados pasarian ~0.65 A fijos
    if (leerI(activo == 1 ? pinI1 : pinI2) > 300) {
      apagar();
      Serial.println("*** Corriente alta al 100 %: apagado para no quemar el shunt de 1 ohm.");
      Serial.println("    Desconecta los 12 V para usar a/c, o usa b/d con los 12 V conectados.");
    }
  }

  if (activo != 0) {
    if (millis() - tUltimo >= 1000) {
      tUltimo = millis();
      estado();
    }
    if ((long)(millis() - tFin) >= 0) {
      apagar();
      Serial.println("Apagado automatico.");
    }
  }
}
