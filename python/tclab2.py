# -*- coding: utf-8 -*-
"""
tclab2.py - libreria minima para hablar con la planta TCLAB-2 ICARO desde Python.

Requiere el firmware de la carpeta firmware/ cargado en el Arduino y pyserial:
    python -m pip install pyserial

Uso basico:
    from tclab2 import TCLab2
    with TCLab2() as lab:
        lab.Q1 = 30                 # calentador 1 al 30 %
        print(lab.T1, lab.T3)       # temperaturas en C (sensor 1 y ambiente)

Nomenclatura (la misma de todo el repositorio):
    calentador 1 / sensor 1 / corriente 1      calentador 2 / sensor 2 / corriente 2
    sensor 3 = temperatura ambiente

Seguridad incluida:
  - al salir del bloque `with` (tambien con Ctrl+C o un error) se apagan los calentadores;
  - si el sensor 1 o el 2 superan T_MAX (75 C por defecto), se apagan los calentadores y
    se lanza una excepcion.
El firmware NO apaga los calentadores si el programa muere de golpe (por ejemplo, si
cierras la terminal a la fuerza): usa siempre `with`.
"""
import time

import serial
from serial.tools import list_ports

__all__ = ["TCLab2", "ErrorTCLab2", "SobreTemperatura"]


class ErrorTCLab2(Exception):
    """Error de comunicacion con la placa."""


class SobreTemperatura(ErrorTCLab2):
    """Un sensor supero T_MAX; los calentadores ya se apagaron."""


def _buscar_puerto():
    for p in list_ports.comports():
        d = (p.description or "").lower()
        if "arduino" in d or "uno" in d or "usb" in d:
            return p.device
    raise ErrorTCLab2("No encontre el Arduino. Conectalo por USB o pasa port='COMx'.")


class TCLab2:
    def __init__(self, port=None, baud=115200, T_MAX=75.0, timeout=2.0, conexion=None):
        """
        port     'COM5', '/dev/ttyACM0', etc. None = lo detecta solo.
        T_MAX    limite de temperatura (C) para el sensor 1 y el 2.
        conexion objeto tipo Serial ya abierto (solo para pruebas sin hardware).
        """
        self.T_MAX = float(T_MAX)
        self._q = [0.0, 0.0]
        self._t_inicio = None
        if conexion is not None:
            self._ser = conexion
        else:
            port = port or _buscar_puerto()
            self._ser = serial.Serial(port, baud, timeout=timeout)
            time.sleep(2.5)                       # el Arduino se reinicia al abrir el puerto
            self._ser.reset_input_buffer()
        self.version = self._cmd("VER")
        if "TCLab" not in self.version:
            self._ser.close()
            raise ErrorTCLab2(
                f"La placa respondio '{self.version}'. Carga firmware/TCLAB2_firmware en el Arduino."
            )
        self.X()

    # ---------- comunicacion ----------
    def _cmd(self, texto):
        try:
            self._ser.write((texto + "\n").encode())
            resp = self._ser.readline().decode(errors="ignore").strip()
        except Exception as e:
            raise ErrorTCLab2(f"Error de comunicacion: {e}")
        if resp == "":
            raise ErrorTCLab2(f"Sin respuesta a '{texto}' (puerto ocupado o firmware equivocado).")
        return resp

    def _leer(self, texto):
        try:
            return float(self._cmd(texto))
        except ValueError:
            raise ErrorTCLab2(f"Respuesta no numerica a '{texto}'")

    def _revisar(self, T1, T2):
        if max(T1, T2) > self.T_MAX:
            self.X()
            raise SobreTemperatura(
                f"Temperatura {max(T1, T2):.1f} C mayor que T_MAX={self.T_MAX:.0f} C: calentadores apagados."
            )

    # ---------- temperaturas (C) ----------
    @property
    def T1(self):
        """Sensor 1, pegado al calentador 1."""
        T = self._leer("T1")
        self._revisar(T, -1e9)
        return T

    @property
    def T2(self):
        """Sensor 2, pegado al calentador 2."""
        T = self._leer("T2")
        self._revisar(-1e9, T)
        return T

    @property
    def T3(self):
        """Sensor 3: temperatura ambiente."""
        return self._leer("T3")

    # ---------- corrientes (mA, mientras el transistor conduce) ----------
    @property
    def I1(self):
        return self._leer("I1")

    @property
    def I2(self):
        return self._leer("I2")

    # ---------- calentadores (0 a 100 %) ----------
    @property
    def Q1(self):
        return self._q[0]

    @Q1.setter
    def Q1(self, valor):
        self._q[0] = self._poner(1, valor)

    @property
    def Q2(self):
        return self._q[1]

    @Q2.setter
    def Q2(self, valor):
        self._q[1] = self._poner(2, valor)

    def _poner(self, h, valor):
        valor = max(0.0, min(100.0, float(valor)))
        self._cmd(f"Q{h} {valor:.1f}")
        return valor

    def X(self):
        """Apaga los dos calentadores."""
        self._cmd("X")
        self._q = [0.0, 0.0]

    def scan(self):
        """Lee todo de una vez y revisa T_MAX. Devuelve un diccionario."""
        T1, T2, T3 = self._leer("T1"), self._leer("T2"), self._leer("T3")
        self._revisar(T1, T2)
        return {"T1": T1, "T2": T2, "T3": T3,
                "I1": self._leer("I1"), "I2": self._leer("I2"),
                "Q1": self._q[0], "Q2": self._q[1]}

    # ---------- reloj de muestreo ----------
    def clock(self, duracion, dt=1.0):
        """
        Generador que entrega el tiempo (s) cada `dt` segundos reales, durante `duracion`.
            for t in lab.clock(600, 1.0):
                ...
        Si el cuerpo del ciclo tarda mas que dt, se salta la espera (no acumula retraso).
        """
        t0 = time.time()
        n = 0
        while True:
            t = time.time() - t0
            if t > duracion:
                return
            yield n * dt
            n += 1
            espera = t0 + n * dt - time.time()
            if espera > 0:
                time.sleep(espera)

    # ---------- cierre ----------
    def close(self):
        try:
            self.X()
        finally:
            try:
                self._ser.close()
            except Exception:
                pass

    def __enter__(self):
        return self

    def __exit__(self, tipo, valor, tb):
        self.close()
        return False
