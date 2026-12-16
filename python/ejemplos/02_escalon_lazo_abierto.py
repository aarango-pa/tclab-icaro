# -*- coding: utf-8 -*-
"""
Ejemplo 2: prueba de escalon en lazo abierto (para identificar la planta).

Deja la planta quieta hasta que el sensor 1 este cerca de la temperatura ambiente, aplica
un escalon de potencia al calentador 1 y guarda T1, T3 y Q1 en un CSV.
Usa una potencia baja: con el limite de PWM por defecto (P = 100), Q = 100 % ya es mucho
y la planta llega a ~70 C con solo Q ~ 35 %.

Salida: escalon.csv (columnas t_s, T1_C, T3_C, Q1_pct) y escalon.png
Luego usa 05_identificar_modelo.py para ajustar un modelo.
"""
import csv
import os
import sys

import matplotlib.pyplot as plt

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from tclab2 import TCLab2, SobreTemperatura

# ---------- parametros ----------
Q_ESCALON = 20.0        # % del calentador 1 durante el escalon
T_REPOSO = 30.0         # s en reposo antes del escalon (linea base)
T_TOTAL = 900.0         # s de duracion total
DT = 1.0                # s entre muestras
ARCHIVO = "escalon.csv"

t, T1, T3, Q1 = [], [], [], []
with TCLab2() as lab:
    print(f"Escalon de {Q_ESCALON:.0f} % en el calentador 1 a los {T_REPOSO:.0f} s. Ctrl+C para parar.")
    try:
        for ti in lab.clock(T_TOTAL, DT):
            lab.Q1 = Q_ESCALON if ti >= T_REPOSO else 0.0
            t.append(ti)
            T1.append(lab.T1)
            T3.append(lab.T3)
            Q1.append(lab.Q1)
            print(f"t={ti:5.0f} s  T1={T1[-1]:6.2f}  T3={T3[-1]:6.2f}  Q1={Q1[-1]:4.0f} %", end="\r")
    except (KeyboardInterrupt, SobreTemperatura) as e:
        print(f"\nParado ({type(e).__name__}): se guardan los datos tomados.")

with open(ARCHIVO, "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["t_s", "T1_C", "T3_C", "Q1_pct"])
    w.writerows(zip(t, T1, T3, Q1))
print(f"\nGuardado {ARCHIVO}")

fig, (a1, a2) = plt.subplots(2, 1, sharex=True)
a1.plot(t, T1, label="T1 (sensor 1)")
a1.plot(t, T3, label="T3 (ambiente)")
a1.set_ylabel("Temperatura (C)")
a1.legend()
a1.grid(True)
a2.step(t, Q1, where="post")
a2.set_ylabel("Q1 (%)")
a2.set_xlabel("Tiempo (s)")
a2.grid(True)
fig.savefig("escalon.png", dpi=120)
plt.show()
