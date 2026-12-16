/*
  TCLAB-2 ICARO - Prueba 2: comprobar que cada sensor esta con su calentador
  Arduino UNO R4 WiFi o UNO R3.

  Calentador 1 (D3) debe calentar el sensor 1 (A4)
  Calentador 2 (D5) debe calentar el sensor 2 (A1)
  El sensor 3 (A0) mide el ambiente y no debe calentarse.

  Uso:
   1) Sube este sketch.  2) Conecta los 12 V; planta quieta y sin corrientes de aire.
   3) Abre el Monitor Serie a 115200 (Nueva linea) y envia  G
   4) Espera ~2.5 min sin tocar la planta. Al final imprime el resultado.
   Enviar X durante la prueba la aborta y apaga los calentadores.

  La prueba mide la deriva en reposo y la resta, porque el PWM mete un salto
  instantaneo de ruido en las lecturas del ADC; por eso mira la pendiente del
  calentamiento y no solo la diferencia entre el valor inicial y el final.
*/

// ----- pines (placa TCLAB-2 ICARO) -----
const int pinSens[3] = {A4, A1, A0};                         // sensor 1, 2, 3
const char* nomSens[3] = {"sensor 1 (A4)", "sensor 2 (A1)", "sensor 3 (A0)"};
const int pinQ[2]  = {3, 5};                                 // calentador 1 -> D3, calentador 2 -> D5
const int pinI[2]  = {A3, A2};                               // corriente calentador 1 / 2
const float Plim[2] = {100.0, 100.0};                        // limite de PWM (como el firmware)

// ----- parametros de la prueba -----
const float TEST_Q   = 50.0;    // % del calentador durante la prueba
const int   T_PRE    = 15;      // s en reposo antes de calentar (mide la deriva)
const int   T_HEAT   = 45;      // s con el calentador encendido
const int   T_ENTRE  = 20;      // s de pausa entre calentador 1 y 2
const float T_ABORTA = 60.0;    // C: apaga todo si algun sensor pasa de aqui
const float MIN_SUBIDA = 0.3;   // C: por debajo no se considera cambio claro

float muestras[3][T_HEAT + 1];
float pre[3][T_PRE + 1];
float subida[2][3];             // subida[calentador][sensor] en C (corregida por deriva)

float leerTemp(int pin) {
  float s = 0;
  for (int i = 0; i < 20; i++) s += analogRead(pin) * 0.48828125;   // 5000 mV/1024/10 mV/C
  return s / 20.0;
}

float leerI(int pin) {
  float s = 0;
  for (int i = 0; i < 20; i++) s += analogRead(pin) * 5000.0 / 1023.0;
  return s / 20.0;
}

void apagar() {
  analogWrite(pinQ[0], 0);
  analogWrite(pinQ[1], 0);
}

bool abortado() {
  // Ignora saltos de linea (el Monitor Serie los manda aparte); solo aborta con X
  while (Serial.available() > 0) {
    char c = Serial.read();
    if (c == 'x' || c == 'X') {
      apagar();
      Serial.println("\n*** Prueba abortada por el usuario. Calentadores apagados.");
      return true;
    }
  }
  return false;
}

float prom(float *v, int a, int b) {       // promedio de v[a..b]
  float s = 0;
  for (int i = a; i <= b; i++) s += v[i];
  return s / (b - a + 1);
}

// devuelve false si se aborta
bool probarCalentador(int h) {
  Serial.print("\n=== Calentador "); Serial.print(h + 1);
  Serial.print(" (D"); Serial.print(pinQ[h]); Serial.println(") ===");

  // --- reposo: mide la deriva de cada sensor ---
  Serial.println("Reposo (calentadores apagados)...");
  for (int t = 0; t <= T_PRE; t++) {
    unsigned long t0 = millis();
    for (int s = 0; s < 3; s++) pre[s][t] = leerTemp(pinSens[s]);
    if (abortado()) return false;
    while (millis() - t0 < 1000) {}
  }
  float deriva[3];                          // C por segundo
  for (int s = 0; s < 3; s++)
    deriva[s] = (prom(pre[s], T_PRE - 4, T_PRE) - prom(pre[s], 0, 4)) / (T_PRE - 4);

  // --- calentamiento ---
  Serial.print("Calentando al "); Serial.print(TEST_Q, 0); Serial.println(" %...");
  Serial.println("  t(s)  sensor1  sensor2  sensor3   I(mA)");
  analogWrite(pinQ[h], (TEST_Q * Plim[h]) / 100.0);

  for (int t = 0; t <= T_HEAT; t++) {
    unsigned long t0 = millis();
    for (int s = 0; s < 3; s++) {
      muestras[s][t] = leerTemp(pinSens[s]);
      if (muestras[s][t] > T_ABORTA) {
        apagar();
        Serial.println("*** Temperatura maxima superada. Calentadores apagados.");
        return false;
      }
    }
    if (t % 5 == 0) {
      Serial.print(t < 10 ? "   " : "  "); Serial.print(t);
      for (int s = 0; s < 3; s++) { Serial.print("    "); Serial.print(muestras[s][t], 2); }
      Serial.print("    "); Serial.println(leerI(pinI[h]), 0);
    }
    if (abortado()) return false;
    while (millis() - t0 < 1000) {}
  }
  apagar();

  // Se ignoran los primeros 10 s (salto de ruido del PWM) y se mide la pendiente
  // entre 10-14 s y 40-44 s, restando la deriva en reposo.
  const int a0 = 10, a1 = 14, b0 = T_HEAT - 5, b1 = T_HEAT - 1;
  float dt = ((b0 + b1) - (a0 + a1)) / 2.0;
  for (int s = 0; s < 3; s++) {
    float pend = (prom(muestras[s], b0, b1) - prom(muestras[s], a0, a1)) / dt;
    subida[h][s] = (pend - deriva[s]) * 30.0;     // subida equivalente en 30 s
  }
  Serial.println("Calentamiento terminado, calentador apagado.");
  return true;
}

void resultado() {
  Serial.println("\n================ RESULTADO ================");
  Serial.println("Subida (C en 30 s, sin deriva ni salto de PWM):");
  Serial.println("               sensor1  sensor2  sensor3");
  int mejor[2];
  for (int h = 0; h < 2; h++) {
    Serial.print("Calentador "); Serial.print(h + 1); Serial.print("  ");
    mejor[h] = 0;
    for (int s = 0; s < 3; s++) {
      Serial.print(subida[h][s] >= 0 ? "  +" : "  ");
      Serial.print(subida[h][s], 2);
      if (subida[h][s] > subida[h][mejor[h]]) mejor[h] = s;
    }
    Serial.println();
  }
  Serial.println();
  for (int h = 0; h < 2; h++) {
    Serial.print("Calentador "); Serial.print(h + 1); Serial.print(" (D"); Serial.print(pinQ[h]); Serial.print(") -> ");
    if (subida[h][mejor[h]] < MIN_SUBIDA) {
      Serial.println("sin cambio claro (revisa 12 V, el LED/transistor o el contacto del sensor).");
    } else {
      Serial.print(nomSens[mejor[h]]);
      Serial.println(mejor[h] == h ? "  -> OK, coincide" : "  -> NO coincide con lo esperado");
    }
  }
  if (mejor[0] == mejor[1]) Serial.println("Aviso: ambos calentadores dieron el mismo sensor; repite la prueba con la planta fria.");
  Serial.println("==========================================");
}

void setup() {
#if defined(ARDUINO_UNOR4_WIFI) || defined(ARDUINO_UNOWIFIR4) || defined(ARDUINO_UNOR4_MINIMA)
  analogReadResolution(10);
#endif
  Serial.begin(115200);
  unsigned long t0 = millis();
  while (!Serial && millis() - t0 < 3000) {}
  apagar();
  Serial.println("TCLAB-2 - prueba de sensores. Envia G para iniciar (~2.5 min).");
}

void loop() {
  if (Serial.available() > 0) {
    char c = Serial.read();
    delay(200);                                   // deja llegar el salto de linea
    while (Serial.available()) Serial.read();
    if (c != 'G' && c != 'g') return;
    Serial.println("Iniciando. No toques la planta. (Envia X para abortar)");
    if (!probarCalentador(0)) return;
    Serial.print("\nPausa "); Serial.print(T_ENTRE); Serial.println(" s...");
    for (int i = 0; i < T_ENTRE; i++) { delay(1000); if (abortado()) return; }
    if (!probarCalentador(1)) return;
    resultado();
    Serial.println("\nListo. Envia G para repetir.");
  }
}
