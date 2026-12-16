# -*- coding: utf-8 -*-
"""
Ejemplo 3: control ON/OFF con histeresis sobre el calentador 1 (sensor 1).
Es el controlador mas simple: enciende por debajo de SP - H y apaga por encima de SP + H.
Guarda onoff.csv y onoff.png.
"""
import csv
import os
import sys

import matplotlib.pyplot as plt

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from tclab2 import TCLab2, SobreTemperatura

SP = 40.0               # C, temperatura deseada del sensor 1
H = 0.5                 # C, mitad de la banda de histeresis
Q_ON = 30.0             # % cuando esta encendido
T_TOTAL = 600.0         # s
DT = 1.0

t, T1, Q1 = [], [], []
with TCLab2() as lab:
    encendido = False
    try:
        for ti in lab.clock(T_TOTAL, DT):
            T = lab.T1
            if T < SP - H:
                encendido = True
            elif T > SP + H:
                encendido = False
            lab.Q1 = Q_ON if encendido else 0.0
            t.append(ti)
            T1.append(T)
            Q1.append(lab.Q1)
            print(f"t={ti:5.0f} s  T1={T:6.2f}  SP={SP:.1f}  Q1={lab.Q1:4.0f} %", end="\r")
    except (KeyboardInterrupt, SobreTemperatura) as e:
        print(f"\nParado ({type(e).__name__}): se guardan los datos tomados.")

with open("onoff.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["t_s", "T1_C", "Q1_pct"])
    w.writerows(zip(t, T1, Q1))

fig, (a1, a2) = plt.subplots(2, 1, sharex=True)
a1.plot(t, T1, label="T1")
a1.axhline(SP, color="k", ls="--", label="consigna")
a1.set_ylabel("Temperatura (C)")
a1.legend()
a1.grid(True)
a2.step(t, Q1, where="post")
a2.set_ylabel("Q1 (%)")
a2.set_xlabel("Tiempo (s)")
a2.grid(True)
fig.savefig("onoff.png", dpi=120)
plt.show()
