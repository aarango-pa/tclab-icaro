# -*- coding: utf-8 -*-
"""
Ejemplo 4: control PI discreto sobre el calentador 1 (sensor 1).

    u[k] = Kp*e[k] + I[k],   I[k] = I[k-1] + Ki*Ts*e[k]     (Ki = Kp/Ti)

La salida se limita a 0-100 % y el integrador usa anti-windup por recorte: si la salida
satura, el integrador no sigue creciendo.

Los valores de Kp y Ti son solo de partida. Sintoniza con el modelo que identifiques
(ejemplos 02 y 05) o a mano. Guarda pi.csv y pi.png.
"""
import csv
import os
import sys

import matplotlib.pyplot as plt

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from tclab2 import TCLab2, SobreTemperatura

SP = 40.0               # C, consigna del sensor 1
KP = 2.0                # % por C
TI = 100.0              # s (Ki = KP / TI)
Q_MAX = 50.0            # % tope de la salida (protege la planta mientras pruebas)
T_TOTAL = 900.0         # s
TS = 1.0                # s, periodo de muestreo

KI = KP / TI
t, T1, Q1, SPs = [], [], [], []
with TCLab2() as lab:
    integral = 0.0
    try:
        for ti in lab.clock(T_TOTAL, TS):
            T = lab.T1
            e = SP - T
            u_sin_sat = KP * e + integral
            u = max(0.0, min(Q_MAX, u_sin_sat))
            if u == u_sin_sat:                 # anti-windup: integra solo si no satura
                integral += KI * TS * e
            lab.Q1 = u
            t.append(ti)
            T1.append(T)
            Q1.append(u)
            SPs.append(SP)
            print(f"t={ti:5.0f} s  T1={T:6.2f}  SP={SP:.1f}  Q1={u:5.1f} %", end="\r")
    except (KeyboardInterrupt, SobreTemperatura) as e:
        print(f"\nParado ({type(e).__name__}): se guardan los datos tomados.")

with open("pi.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["t_s", "T1_C", "SP_C", "Q1_pct"])
    w.writerows(zip(t, T1, SPs, Q1))

fig, (a1, a2) = plt.subplots(2, 1, sharex=True)
a1.plot(t, T1, label="T1")
a1.plot(t, SPs, "k--", label="consigna")
a1.set_ylabel("Temperatura (C)")
a1.legend()
a1.grid(True)
a2.plot(t, Q1)
a2.set_ylabel("Q1 (%)")
a2.set_xlabel("Tiempo (s)")
a2.grid(True)
fig.savefig("pi.png", dpi=120)
plt.show()
