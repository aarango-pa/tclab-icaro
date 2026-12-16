# -*- coding: utf-8 -*-
"""
Ejemplo 1: leer sensores con los calentadores apagados.
Imprime temperaturas (sensor 1, 2 y ambiente) y corrientes cada segundo durante 20 s.
Sirve para comprobar que Python y la placa se entienden.
"""
import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
from tclab2 import TCLab2

with TCLab2() as lab:
    print("Firmware:", lab.version)
    print(" t(s)   T1     T2     T3   I1(mA) I2(mA)")
    for t in lab.clock(20, 1.0):
        d = lab.scan()
        print(f"{t:5.0f} {d['T1']:6.2f} {d['T2']:6.2f} {d['T3']:6.2f} {d['I1']:6.0f} {d['I2']:6.0f}")
