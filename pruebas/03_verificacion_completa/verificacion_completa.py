# -*- coding: utf-8 -*-
"""
TCLAB-2 ICARO - Verificacion completa (Python)

Funciona con el sketch 03_verificacion_completa.ino cargado en el Arduino.
Con dos deslizadores le indicas la potencia de cada calentador de 0 a 100 %
(100 % = PWM 130 de 255). El programa grafica en vivo:
  - la temperatura de los 3 sensores (sensor 1 = calentador 1, sensor 2 =
    calentador 2, sensor 3 = ambiente),
  - la corriente consumida por cada calentador,
  - la potencia aplicada (PWM en %),
y un panel te dice si todo funciona (comunicacion, sensores, corriente de cada
calentador y si su sensor responde).

Requisitos:  python -m pip install pyserial matplotlib
Antes de correr: cierra el Monitor Serie del Arduino IDE y enciende los 12 V.
Al cerrar la ventana (o con Ctrl+C) se apagan los calentadores y se guardan
verificacion.csv y verificacion.png.
"""
import time
from collections import deque

import matplotlib.pyplot as plt
from matplotlib.widgets import Button, Slider
import serial
from serial.tools import list_ports

# ---------------- Configuracion ----------------
PUERTO = None            # None = detecta solo; o "COM5"
BAUD = 115200
PWM_MAX = 130            # PWM (de 255) al 100 %; debe coincidir con el .ino
VENTANA_S = 300          # segundos que se ven en las graficas
T_PY_MAX = 75.0          # C: si el sensor 1 o el 2 pasan de aqui, se apagan los calentadores
I_MIN_MA = 100.0         # mA: por debajo, con el calentador encendido, se avisa "sin corriente"
Q_MIN_VERIF = 10.0       # % minimo para comprobar corriente y respuesta del sensor
T_RESPUESTA_S = 40.0     # s con el calentador encendido antes de juzgar si el sensor responde
DT_RESPUESTA = 0.5       # C que debe subir el sensor del calentador en ese tiempo
CSV = "verificacion.csv"
PNG = "verificacion.png"

COL_C1 = "#d62728"       # calentador 1 / sensor 1
COL_C2 = "#1f77b4"       # calentador 2 / sensor 2
COL_AMB = "#7f7f7f"      # sensor 3 (ambiente)


def buscar_puerto():
    if PUERTO:
        return PUERTO
    for p in list_ports.comports():
        d = (p.description or "").lower()
        if "arduino" in d or "uno" in d or "usb" in d:
            return p.device
    raise SystemExit("No encontre el Arduino. Pon PUERTO = 'COMx' en el script.")


class App:
    NOMBRES = ("sensor 1 (A4)", "sensor 2 (A1)", "sensor 3 (A0)")

    def __init__(self, ser):
        self.ser = ser
        self.buf = b""
        self.t0 = time.time()
        self.q = [0.0, 0.0]              # lo que indican los deslizadores
        self.q_aplicado = [0.0, 0.0]     # lo que informa el Arduino
        self.ult_envio = 0.0
        self.t_dato = None               # instante del ultimo dato recibido
        self.nuevo = False
        self.t_on = [None, None]         # cuando se encendio cada calentador
        self.T_on = [None, None]         # temperatura de su sensor en ese momento
        self.aviso = ""
        self.ignorar_cb = False
        n = 7200
        claves = ("t", "T1", "T2", "T3", "I1c", "I2c", "Q1", "Q2", "I1p", "I2p")
        self.d = {k: deque(maxlen=n) for k in claves}
        self.construir_figura()

    # ---------------- interfaz ----------------
    def construir_figura(self):
        self.fig = plt.figure(figsize=(12, 8))
        self.fig.suptitle("TCLAB-2 ICARO - verificacion completa", fontsize=13)
        self.ax_t = self.fig.add_axes([0.07, 0.68, 0.60, 0.25])
        self.ax_i = self.fig.add_axes([0.07, 0.45, 0.60, 0.19], sharex=self.ax_t)
        self.ax_q = self.fig.add_axes([0.07, 0.24, 0.60, 0.16], sharex=self.ax_t)

        self.l_t1, = self.ax_t.plot([], [], color=COL_C1, lw=2, label="Sensor 1 (A4, calentador 1)")
        self.l_t2, = self.ax_t.plot([], [], color=COL_C2, lw=2, label="Sensor 2 (A1, calentador 2)")
        self.l_t3, = self.ax_t.plot([], [], color=COL_AMB, lw=2, label="Sensor 3 (A0, ambiente)")
        self.ax_t.set_ylabel("Temperatura (°C)")
        self.ax_t.legend(loc="upper left", fontsize=8)

        self.l_i1, = self.ax_i.plot([], [], color=COL_C1, lw=2, label="Calentador 1")
        self.l_i2, = self.ax_i.plot([], [], color=COL_C2, lw=2, label="Calentador 2")
        self.ax_i.set_ylabel("Corriente\npromedio (mA)")
        self.ax_i.legend(loc="upper left", fontsize=8)

        self.l_q1, = self.ax_q.plot([], [], color=COL_C1, lw=2, label="Calentador 1")
        self.l_q2, = self.ax_q.plot([], [], color=COL_C2, lw=2, label="Calentador 2")
        self.ax_q.set_ylabel("PWM aplicado\n(% de 130)")
        self.ax_q.set_xlabel("Tiempo (s)")
        self.ax_q.set_ylim(-5, 105)
        self.ax_q.legend(loc="upper left", fontsize=8)
        plt.setp(self.ax_t.get_xticklabels(), visible=False)
        plt.setp(self.ax_i.get_xticklabels(), visible=False)
        for ax in (self.ax_t, self.ax_i, self.ax_q):
            ax.grid(True, alpha=0.4)

        self.ax_txt = self.fig.add_axes([0.70, 0.24, 0.29, 0.69])
        self.ax_txt.axis("off")
        self.txt = self.ax_txt.text(0, 1, "", va="top", ha="left", family="monospace", fontsize=8.5)

        ax_s1 = self.fig.add_axes([0.14, 0.095, 0.36, 0.03])
        ax_s2 = self.fig.add_axes([0.14, 0.045, 0.36, 0.03])
        self.s1 = Slider(ax_s1, "Calentador 1 (%)", 0, 100, valinit=0, valstep=1, color=COL_C1)
        self.s2 = Slider(ax_s2, "Calentador 2 (%)", 0, 100, valinit=0, valstep=1, color=COL_C2)
        self.s1.on_changed(lambda v: self.cambio(0, v))
        self.s2.on_changed(lambda v: self.cambio(1, v))
        ax_b = self.fig.add_axes([0.58, 0.045, 0.12, 0.08])
        self.btn = Button(ax_b, "APAGAR TODO", color="#f4b6b6", hovercolor="#ee8888")
        self.btn.on_clicked(lambda e: self.apagar_todo("Apagado con el boton."))
        self.fig.text(0.72, 0.065, "100 % = PWM 130 de 255", fontsize=9)

    # ---------------- comunicacion ----------------
    def enviar(self, texto):
        try:
            self.ser.write(texto.encode())
        except Exception as e:
            self.aviso = f"Error al escribir en el puerto: {e}"

    def enviar_q(self):
        self.enviar(f"Q1 {self.q[0]:.0f}\nQ2 {self.q[1]:.0f}\n")
        self.ult_envio = time.time()

    def cambio(self, h, valor):
        if self.ignorar_cb:
            return
        self.q[h] = float(valor)
        self.enviar_q()

    def apagar_todo(self, motivo):
        self.ignorar_cb = True
        self.s1.set_val(0)
        self.s2.set_val(0)
        self.ignorar_cb = False
        self.q = [0.0, 0.0]
        self.enviar("X\n")
        self.aviso = motivo

    def leer(self):
        try:
            n = self.ser.in_waiting
            if n:
                self.buf += self.ser.read(n)
        except Exception as e:
            self.aviso = f"Error al leer el puerto: {e}"
            return
        while b"\n" in self.buf:
            linea, self.buf = self.buf.split(b"\n", 1)
            texto = linea.decode(errors="ignore").strip()
            if texto.startswith("D,"):
                self.procesar(texto)
            elif texto:
                print(texto)
                if texto.startswith(("CORTE", "WATCHDOG")):
                    self.aviso = texto

    def procesar(self, texto):
        try:
            p = texto.split(",")
            if len(p) != 9:
                return
            T1, T2, T3, I1c, I2c, Q1, Q2 = (float(x) for x in p[2:9])
        except ValueError:
            return
        t = time.time() - self.t0
        self.t_dato = time.time()
        self.q_aplicado = [Q1, Q2]
        # corriente promedio estimada = corriente en conduccion x ciclo util
        duty1 = round(Q1 * PWM_MAX / 100.0) / 255.0
        duty2 = round(Q2 * PWM_MAX / 100.0) / 255.0
        for k, v in zip(("t", "T1", "T2", "T3", "I1c", "I2c", "Q1", "Q2", "I1p", "I2p"),
                        (t, T1, T2, T3, I1c, I2c, Q1, Q2, I1c * duty1, I2c * duty2)):
            self.d[k].append(v)
        self.nuevo = True
        # seguimiento de cuando se enciende cada calentador (para ver si su sensor responde)
        for h, (Q, T) in enumerate(((Q1, T1), (Q2, T2))):
            if Q >= Q_MIN_VERIF:
                if self.t_on[h] is None:
                    self.t_on[h] = t
                    self.T_on[h] = T
            else:
                self.t_on[h] = None
                self.T_on[h] = None
        if max(T1, T2) > T_PY_MAX:
            self.apagar_todo(f"Temperatura mayor de {T_PY_MAX:.0f} C: calentadores apagados.")

    # ---------------- verificacion ----------------
    def panel(self):
        d = self.d
        if self.t_dato is None or time.time() - self.t_dato > 3.0:
            return "VERIFICACION\n\nComunicacion: SIN DATOS\n(revisa el puerto, que el\nMonitor Serie este cerrado\ny el sketch 03 cargado)"
        T = [d["T1"][-1], d["T2"][-1], d["T3"][-1]]
        Ic = [d["I1c"][-1], d["I2c"][-1]]
        Ip = [d["I1p"][-1], d["I2p"][-1]]
        Qa = self.q_aplicado
        L = ["VERIFICACION", "", "Comunicacion: OK", ""]
        L.append("Sensores")
        for i in range(3):
            ok = "OK" if 5.0 <= T[i] <= 70.0 else "FUERA DE RANGO"
            L.append(f" {self.NOMBRES[i]}")
            L.append(f"   {T[i]:6.2f} C  {ok}")
        for h in range(2):
            L.append("")
            L.append(f"Calentador {h + 1} ({'D3' if h == 0 else 'D5'})")
            pwm = round(Qa[h] * PWM_MAX / 100.0)
            L.append(f" Q={Qa[h]:5.1f} %  PWM={pwm}")
            L.append(f" corriente en conduccion: {Ic[h]:4.0f} mA")
            L.append(f" corriente promedio:      {Ip[h]:4.0f} mA")
            if Qa[h] < Q_MIN_VERIF:
                L.append(" estado: apagado")
            elif Ic[h] >= I_MIN_MA:
                L.append(" corriente: OK")
            else:
                L.append(" corriente: SIN CORRIENTE")
                L.append("  (12 V, shunt de 1 ohm o Q)")
            if self.t_on[h] is not None:
                dt = d["t"][-1] - self.t_on[h]
                dT = T[h] - self.T_on[h]
                if dt < T_RESPUESTA_S:
                    L.append(f" sensor: midiendo ({dt:.0f}/{T_RESPUESTA_S:.0f} s)")
                elif dT >= DT_RESPUESTA:
                    L.append(f" sensor {h + 1}: responde ({dT:+.1f} C)")
                else:
                    L.append(f" sensor {h + 1}: SIN RESPUESTA ({dT:+.1f} C)")
        if self.aviso:
            L += ["", "AVISO:", self.aviso]
        return "\n".join(L)

    # ---------------- graficas ----------------
    def refrescar(self):
        d = self.d
        t = list(d["t"])
        for ln, k in ((self.l_t1, "T1"), (self.l_t2, "T2"), (self.l_t3, "T3"),
                      (self.l_i1, "I1p"), (self.l_i2, "I2p"),
                      (self.l_q1, "Q1"), (self.l_q2, "Q2")):
            ln.set_data(t, list(d[k]))
        if t:
            self.ax_t.set_xlim(max(0.0, t[-1] - VENTANA_S), max(t[-1], 10.0))
        self.ax_t.relim()
        self.ax_t.autoscale_view(scalex=False)
        ymax = max([100.0] + list(d["I1p"]) + list(d["I2p"]))
        self.ax_i.set_ylim(-5, ymax * 1.1)
        self.nuevo = False

    def paso(self):
        self.leer()
        if time.time() - self.ult_envio >= 1.0:       # reenvio cada segundo (el .ino apaga a los 5 s)
            self.enviar_q()
        if self.nuevo:
            self.refrescar()
        self.txt.set_text(self.panel())

    def guardar(self):
        d = self.d
        try:
            with open(CSV, "w", encoding="utf-8") as f:
                f.write("t_s,T1_C,T2_C,T3_C,I1_conduccion_mA,I2_conduccion_mA,Q1_pct,Q2_pct,I1_prom_mA,I2_prom_mA\n")
                for fila in zip(*(d[k] for k in ("t", "T1", "T2", "T3", "I1c", "I2c", "Q1", "Q2", "I1p", "I2p"))):
                    f.write(",".join(f"{v:.3f}" for v in fila) + "\n")
            self.fig.savefig(PNG, dpi=120)
            print(f"Guardados {CSV} y {PNG}")
        except Exception as e:
            print("No pude guardar los archivos:", e)

    def correr(self):
        try:
            while plt.fignum_exists(self.fig.number):
                self.paso()
                plt.pause(0.05)
        except KeyboardInterrupt:
            print("Interrumpido por el usuario")
        finally:
            self.cerrar()

    def cerrar(self):
        try:
            self.enviar("X\n")
            time.sleep(0.2)
            self.ser.close()
        except Exception:
            pass
        self.guardar()


def main():
    puerto = buscar_puerto()
    print("Conectando a", puerto)
    ser = serial.Serial(puerto, BAUD, timeout=0.05)
    time.sleep(2.5)                      # deja arrancar el Arduino (se reinicia al abrir el puerto)
    ser.reset_input_buffer()
    app = App(ser)
    print("Listo. Mueve los deslizadores para encender los calentadores (0 a 100 %).")
    app.correr()


if __name__ == "__main__":
    main()
