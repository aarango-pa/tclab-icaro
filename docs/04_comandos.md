# 4. Referencia del firmware y de `tclab2.py`

## Comandos del firmware (`firmware/TCLAB2_firmware`)

Se envían por serie a **115200** baudios, terminados en salto de línea. No distinguen mayúsculas. Cada
comando responde con una línea.

| Comando | Qué hace |
|---|---|
| `Q1 x` / `Q2 x` | Calentador 1 / 2 a `x` %, de 0 a 100. Responde con el valor aplicado. |
| `T1` `T2` `T3` | Temperatura en °C del sensor 1, sensor 2 y ambiente |
| `I1` `I2` | Corriente de cada calentador en mA (mientras el transistor conduce) |
| `R1` `R2` | Lee el valor actual de Q1 / Q2 |
| `SCAN` | T1, T2, T3, I1, I2, Q1, Q2 (un valor por línea) |
| `P1 x` / `P2 x` | Límite de PWM del calentador 1 / 2, de 0 a 130 (por defecto 100) |
| `LED x` | LED de estado a `x` % durante 10 s |
| `X` | Para: ambos calentadores a 0 |
| `A` | Apaga los calentadores y responde `Start` |
| `VER` | Versión del firmware |

Un comando desconocido apaga los dos calentadores por seguridad.

### Límite de PWM

`Q = 100 %` no es PWM completo: el PWM real es `Q × P / 100` (sobre 255). `P` cambia la **ganancia** de la
planta: si identificas un modelo con un `P` y luego lo cambias, el modelo ya no vale. Define `P` una sola
vez, antes de identificar. Detalles de potencia y shunts en [02_seguridad.md](02_seguridad.md).

## Librería `python/tclab2.py`

```python
from tclab2 import TCLab2

with TCLab2() as lab:            # TCLab2(port="COM5") si no lo detecta solo
    lab.Q1 = 30                  # calentador 1 al 30 %
    lab.Q2 = 0
    print(lab.T1, lab.T2, lab.T3)    # °C
    print(lab.I1, lab.I2)            # mA
    d = lab.scan()                   # dict con T1 T2 T3 I1 I2 Q1 Q2, y revisa T_MAX
    for t in lab.clock(600, 1.0):    # tiempo en s, una vez por segundo, 600 s
        ...
```

| Elemento | Descripción |
|---|---|
| `TCLab2(port=None, baud=115200, T_MAX=75.0)` | Abre el puerto y comprueba que responda el firmware. Apaga los calentadores. |
| `lab.Q1`, `lab.Q2` | Calentador 1 y 2, 0 a 100 %. Se escribe y se lee. |
| `lab.T1`, `lab.T2`, `lab.T3` | Temperatura en °C. T1 y T2 revisan `T_MAX`. |
| `lab.I1`, `lab.I2` | Corriente en mA. |
| `lab.scan()` | Lee todo de una vez. |
| `lab.X()` | Apaga los dos calentadores. |
| `lab.clock(duracion, dt)` | Generador de tiempo real, sin acumular retraso. |
| `SobreTemperatura` | Excepción si un sensor pasa de `T_MAX`; los calentadores ya se apagaron. |
| `ErrorTCLab2` | Error de comunicación (sin respuesta, puerto ocupado, firmware equivocado). |

Cada lectura es una consulta serie; para muestrear rápido usa `scan()` una vez por periodo
en lugar de leer varias propiedades.

## Ejemplos (`python/ejemplos`)

| Archivo | Qué hace |
|---|---|
| `01_leer_sensores.py` | Imprime temperaturas y corrientes durante 20 s |
| `02_escalon_lazo_abierto.py` | Escalón de potencia; guarda `escalon.csv` y `escalon.png` |
| `03_control_onoff.py` | Control ON/OFF con histéresis |
| `04_control_PI.py` | PI discreto con anti-windup. Kp y Ti son valores de partida: sintonízalos |
| `05_identificar_modelo.py` | Ajusta un modelo de primer orden con retardo (K, τ, θ) al CSV del escalón |

Ejecútalos desde la carpeta `python/ejemplos`. Cada uno tiene los parámetros al inicio del archivo.
