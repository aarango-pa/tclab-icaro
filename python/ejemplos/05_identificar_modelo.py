# -*- coding: utf-8 -*-
"""
Ejemplo 5: identificar un modelo de primer orden con retardo (FOPDT) a partir del CSV
del ejemplo 02 (escalon.csv).

    T(t) = T0 + K * dQ * (1 - exp(-(t - theta)/tau))   para t >= t_escalon + theta

K = ganancia (C por % de Q), tau = constante de tiempo (s), theta = retardo (s).
Ajusta por minimos cuadrados con scipy y compara contra los datos.

Uso:  python 05_identificar_modelo.py [archivo.csv]
"""
import csv
import sys

import matplotlib.pyplot as plt
import numpy as np
from scipy.optimize import curve_fit

archivo = sys.argv[1] if len(sys.argv) > 1 else "escalon.csv"

t, T, Q = [], [], []
with open(archivo) as f:
    for fila in csv.DictReader(f):
        t.append(float(fila["t_s"]))
        T.append(float(fila["T1_C"]))
        Q.append(float(fila["Q1_pct"]))
t, T, Q = np.array(t), np.array(T), np.array(Q)

# instante y tamano del escalon
i0 = int(np.argmax(Q > 0))
t0 = t[i0]
dQ = Q[-1] - Q[0]
T0 = float(np.mean(T[: max(i0, 3)]))          # linea base antes del escalon
print(f"Escalon de {dQ:.1f} % a los {t0:.0f} s; T0 = {T0:.2f} C")


def modelo(tt, K, tau, theta):
    s = np.clip(tt - t0 - theta, 0.0, None)
    return T0 + K * dQ * (1.0 - np.exp(-s / tau))


p0 = [(T[-1] - T0) / dQ, 100.0, 5.0]
(K, tau, theta), _ = curve_fit(modelo, t, T, p0=p0, bounds=([0, 1, 0], [10, 2000, 100]))
rmse = float(np.sqrt(np.mean((modelo(t, K, tau, theta) - T) ** 2)))
print(f"K = {K:.4f} C/%    tau = {tau:.1f} s    theta = {theta:.1f} s    (error RMS = {rmse:.3f} C)")
print("G(s) = K e^(-theta s) / (tau s + 1)")

plt.plot(t, T, ".", ms=3, label="datos")
plt.plot(t, modelo(t, K, tau, theta), "r", label=f"modelo K={K:.3f}, tau={tau:.0f}, theta={theta:.0f}")
plt.xlabel("Tiempo (s)")
plt.ylabel("T1 (C)")
plt.legend()
plt.grid(True)
plt.savefig("modelo.png", dpi=120)
plt.show()
