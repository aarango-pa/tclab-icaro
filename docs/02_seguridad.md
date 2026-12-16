# 2. Seguridad

## Polaridad de la fuente (lo más importante)

> [!CAUTION]
> **La placa no tiene ninguna protección contra polaridad invertida.**
> Conecta el **positivo (+12 V)** al pin de **J3 junto al capacitor C1** (pin 1, pad cuadrado) y el
> **negativo (GND)** al otro. Invertirlos puede destruir el capacitor electrolítico, el LM358, los
> transistores y los pines del Arduino.

- **Antes de conectar, mide la fuente con el multímetro** y confirma cuál cable es el positivo: no todos
  los adaptadores con jack tienen el positivo en el centro.
- Marca los cables: rojo = +12 V, negro = GND.
- Si usas jack, suelda sus cables a J3 con la polaridad ya comprobada, o usa un conector que solo entre en
  un sentido.
- **Revisa la polaridad cada vez que conectes la fuente.**
- Para una próxima versión de la placa: un MOSFET de canal P en serie (casi no baja tensión; un diodo en
  serie bajaría los 12 V y cambiaría la potencia) y un conector con enclavamiento.

## Resistencias shunt (R1 y R7)

Con 12 V pasan unos 0.65 a 0.8 A por el shunt de 1 Ω mientras el transistor conduce.

- Deben ser de **1/2 W como mínimo** (1 W o 2 W es más seguro). Una resistencia de **1/4 W se quema**
  (ya pasó en una placa: humo y la resistencia rota).
- Sin el shunt, ni el transistor ni su LED tienen camino de retorno a GND: ese calentador deja de
  funcionar y su LED no enciende.
- La potencia promedio en el shunt es `0.44 W × (Q/100) × (P/255)`:

  | Límite `P` (Q = 100 %) | Potencia en el shunt | Frente a 1/4 W | Frente a 1/2 W |
  |---|---|---|---|
  | 100 (por defecto) | ≈ 0.17 W | 69 % | 35 % |
  | 130 (máximo del firmware) | ≈ 0.23 W | 90 % | 45 % |
  | 200 | ≈ 0.35 W | se quema | 70 % |
  | 255 | ≈ 0.44 W | se quema | 88 % |

- El firmware no deja pasar de `P = 130`. No lo cambies (`P_MAX`) si tus shunts son de 1/2 W.
- A PWM completo el TIP41C disiparía ≈ 7.5 W, más de lo que soporta sin disipador.

## Calor

- El TIP41C **es** el calentador: se pone caliente (la planta llega a más de 60 °C). No lo toques mientras
  trabaja ni justo después.
- Haz las pruebas sin corrientes de aire y con la planta quieta.
- Desconecta los 12 V cuando no estés trabajando.

## Protecciones del software

| Dónde | Qué hace |
|---|---|
| Firmware | Apaga los dos calentadores si el sensor 1 o el 2 pasan de **80 °C durante más de 0.5 s seguidos** (un solo pico de ruido no corta). |
| `tclab2.py` | Apaga y lanza `SobreTemperatura` si el sensor 1 o el 2 pasan de `T_MAX` (75 °C por defecto). Apaga al salir del bloque `with`, incluso con Ctrl+C o un error. |
| Prueba 03 | Corta a 80 °C (3 revisiones seguidas) y por falta de comandos (5 s). |

**El firmware base no tiene temporizador de seguridad.** Si el programa del PC se cierra de golpe (cerrar
la terminal a la fuerza, desconectar el USB con el programa corriendo), un calentador encendido sigue
encendido hasta recibir `X`. Usa siempre `with TCLab2() as lab:` y, si quieres estar seguro, desconecta los
12 V al terminar.
