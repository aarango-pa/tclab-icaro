# TCLAB-2 ICARO: guía de la planta, firmware base y ejemplos en Python

![TCLAB-2 ICARO](docs/fotos/tclab-angle.jpg)

> **English summary.** Arduino UNO shield for system identification and temperature control
> (TCLab-style), designed from scratch in **KiCad** and manufactured at **JLCPCB** (batch of 20 boards,
> hand-assembled) for the ICARO research group at Politécnico Colombiano Jaime Isaza Cadavid.
> Two TIP41C transistors act as PWM-driven heaters, three LM35 sensors measure temperature, and an LM358
> reads 1 Ω current shunts. This repository includes the firmware, a minimal Python library, test sketches
> and examples (open-loop step, ON/OFF, PI control and model identification). The documentation below is in Spanish.

Guía para conocer, armar, verificar y programar la planta **TCLAB-2 ICARO**, una placa tipo
[TCLab](https://apmonitor.com/pdc/index.php/Main/ArduinoTemperatureControl) (Temperature Control Lab) que se
monta como *shield* sobre un Arduino Uno. Se usa para **identificación de sistemas y control de
temperatura**. La placa solo mide y actúa; el algoritmo de control vive en tu programa del PC (Python).

> [!CAUTION]
> **Alimenta la placa con la polaridad correcta: no tiene ninguna protección contra polaridad invertida.**
> Conecta el **positivo (+12 V)** al pin de **J3 que está junto al capacitor C1** (pin 1, pad cuadrado) y el
> **negativo (GND)** al otro. Si los inviertes, puedes destruir el capacitor, el LM358 y los transistores.
> **Mide la fuente con el multímetro antes de conectar** y marca los cables (rojo = +12 V, negro = GND).
> Usa siempre **12 V exactos**. Más en [docs/02_seguridad.md](docs/02_seguridad.md).

## Inicio rápido

1. **Lee la seguridad:** [docs/02_seguridad.md](docs/02_seguridad.md) (polaridad, shunts de ≥ 1/2 W, calor).
2. **Sube el firmware:** instala el [Arduino IDE](https://www.arduino.cc/en/software) (para el UNO R4 WiFi,
   el paquete *Arduino UNO R4 Boards*). Abre `firmware/TCLAB2_firmware/TCLAB2_firmware.ino`, elige placa y
   puerto, y pulsa **Subir**. En el Monitor Serie (115200, *Nueva línea*), `VER` debe responder
   `TCLab Firmware 1.5.1 ...`. **Cierra el Monitor Serie** antes de usar Python.
3. **Verifica la placa:** [docs/03_verificacion.md](docs/03_verificacion.md) (pruebas 1, 2 y 3).
4. **Instala Python:** `python -m pip install -r python/requirements.txt`
5. **Prueba el primer ejemplo:** desde `python/ejemplos`, `python 01_leer_sensores.py`.

Con eso ya puedes escribir tu propio código:

```python
import sys; sys.path.insert(0, "python")        # o copia tclab2.py junto a tu script
from tclab2 import TCLab2

with TCLab2() as lab:
    lab.Q1 = 30                                    # calentador 1 al 30 %
    for t in lab.clock(60, 1.0):
        print(t, lab.T1, lab.T3)
```

## Contenido

| Carpeta | Qué hay |
|---|---|
| [`docs/`](docs) | 1. La planta · 2. Seguridad · 3. Verificación · 4. Referencia de comandos y librería · 5. Solución de problemas |
| [`firmware/TCLAB2_firmware`](firmware/TCLAB2_firmware/TCLAB2_firmware.ino) | Firmware base: recibe comandos por serie, mueve los calentadores y lee sensores |
| [`pruebas/`](pruebas) | Sketches y programa de verificación de la placa |
| [`python/tclab2.py`](python/tclab2.py) | Librería mínima para controlar la planta desde Python |
| [`python/ejemplos/`](python/ejemplos) | Leer sensores, escalón en lazo abierto, ON/OFF, PI, identificación de modelo |

## Nomenclatura (la misma en todo el repositorio)

| | Pin del calentador | Sensor | Corriente |
|---|---|---|---|
| **Calentador 1** | **D3** | **Sensor 1** = A4 | **I1** = A3 |
| **Calentador 2** | **D5** | **Sensor 2** = A1 | **I2** = A2 |
| **Sensor 3** (ambiente) | | A0 | |

Cada sensor está pegado al transistor de su calentador. Detalles en
[docs/01_la_planta.md](docs/01_la_planta.md).

## Flujo de trabajo sugerido

1. Verifica la placa (pruebas 1 a 3).
2. Un **escalón en lazo abierto** con potencia baja (`02_escalon_lazo_abierto.py`).
3. **Identifica** un modelo de primer orden con retardo (`05_identificar_modelo.py`).
4. **Diseña** tu controlador con ese modelo y pruébalo en la planta (`04_control_PI.py` como base).

Mantén `P` (límite de PWM) y la fuente de 12 V iguales entre experimentos que quieras comparar.

## Fotos

| Vista superior | Detalle de headers |
|---|---|
| ![Vista superior](docs/fotos/tclab-top.jpg) | ![Headers](docs/fotos/tclab-pins.jpg) |

## Créditos

- **TCLab**: Temperature Control Lab, de John Hedengren y colaboradores (BYU / APMonitor).
- **TCLAB-2**: documento de Jairo Espinosa, Universidad Nacional de Colombia, Facultad de Minas (v0.3, 2020).
- **Firmware base**: Jeffrey Kantor, Bill Tubbs y John Hedengren (2019); modificado por Sergio Andrés
  Castaño Giraldo para TCLAB_CAE 2022; adaptado a la placa TCLAB-2 ICARO.
- **Material del curso y firmware original**: Prof. Mauricio Velásquez Montoya, Politécnico Colombiano
  Jaime Isaza Cadavid.
- **Placa TCLAB-2 ICARO**: diseñada y fabricada por Alejandro Arango Patiño, Politécnico Colombiano Jaime Isaza Cadavid.

## Licencia

MIT (ver [LICENSE](LICENSE)). El firmware base conserva los créditos de sus autores originales.
