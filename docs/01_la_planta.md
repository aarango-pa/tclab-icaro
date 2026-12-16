# 1. La planta

La **TCLAB-2 ICARO** es una placa tipo [TCLab](https://apmonitor.com/pdc/index.php/Main/ArduinoTemperatureControl)
(Temperature Control Lab) que se monta como *shield* sobre un Arduino Uno. Se usa para identificación de
sistemas y control de temperatura. Está basada en el documento *TCLAB-2* de Jairo Espinosa (Universidad
Nacional de Colombia, Facultad de Minas).

La placa **solo mide y actúa**. El procesamiento (consigna, estados, algoritmo de control) vive en el
programa del PC.

![Esquemático](esquematico.png)
![PCB](pcb.png)

## Componentes

| Elemento | Qué hace |
|---|---|
| 2 × **TIP41C** | Cada uno es a la vez interruptor y calentador (se calienta al conducir). Se comanda por PWM. |
| 3 × **LM35** | Sensores de temperatura analógicos (10 mV/°C). Dos están pegados a los transistores; el tercero mide el ambiente. |
| **LM358** (doble) | Amplificador operacional que lee la tensión sobre las resistencias shunt. |
| 2 × **shunt de 1 Ω** | En el emisor de cada TIP41C. 1 mV = 1 mA, así que la tensión sobre el shunt en mV es la corriente en mA. |
| LED de estado | En D9. |
| LED D1 y D2 | Uno por calentador: indican que el pin del Arduino está activo. |

## Nomenclatura (la misma en todo el repositorio)

| | Pin del calentador | Transistor / LED | Sensor | Corriente |
|---|---|---|---|---|
| **Calentador 1** | **D3** | Q2 / D2 | **Sensor 1** = **A4** | **I1** = A3 |
| **Calentador 2** | **D5** | Q1 / D1 | **Sensor 2** = **A1** | **I2** = A2 |
| **Sensor 3** (ambiente) | | | **A0** | |

En el esquemático, los designadores de los transistores van al revés (Q1 es el calentador 2 y Q2 es el
calentador 1). Esta tabla es la referencia. En el firmware y en Python, `Q1`/`T1`/`I1` son el calentador 1
y su sensor, `Q2`/`T2`/`I2` son los del calentador 2, y `T3` es el ambiente.

## Alimentación

- El Arduino se alimenta por **USB** desde el PC.
- Los calentadores se alimentan con una **fuente externa de 12 V** por el conector **J3**, con GND común
  con el Arduino.
- **Usa siempre 12 V exactos.** La potencia del calentador es P = V²/R: cambiar el voltaje cambia mucho el
  calentamiento y rompe la comparación entre experimentos.
- Polaridad de J3 (la placa **no tiene protección**; ver [02_seguridad.md](02_seguridad.md)):

  | J3 | Conecta a |
  |---|---|
  | **Pin 1** (pad cuadrado, el más cercano al capacitor C1) | **+12 V** |
  | **Pin 2** | **GND** |

## Cómo se mide y cómo se actúa

- **Actuar:** `Q` va de 0 a 100 %. El firmware lo convierte en PWM = `Q × P / 100` sobre 255, donde `P` es
  un límite (por defecto 100, máximo 130). Es decir, con los valores por defecto `Q = 100 %` equivale a un
  PWM de 100 de 255 (≈ 39 % de ciclo útil), no a PWM completo.
- **Temperatura:** el firmware promedia 20 lecturas del ADC (referencia de 5 V, 10 bits).
- **Corriente:** la lectura es la corriente **mientras el transistor conduce** (≈ 0.65 a 0.8 A a 12 V),
  no el promedio. El promedio es esa corriente por el ciclo útil. Como el transistor conduce o no
  conduce, la corriente en conducción casi no cambia con `Q`: sirve para saber si el calentador funciona.

## Qué esperar de la planta (valores medidos, orientativos)

| Qué | Valor |
|---|---|
| Corriente en conducción (12 V) | 0.65 a 0.8 A |
| Temperatura alcanzable con `Q ≈ 35 %` (P = 100) | ≈ 70 °C |
| Ruido del PWM en el ADC | picos ocasionales en una lectura; el sensor 3 sube ≈ 1.5 °C al arrancar el PWM |
| Planta | sistema de primer orden con retardo; sus parámetros dependen de `P` y de la ventilación |

Estos valores pueden variar de una placa a otra. Identifica tu propio modelo
(ver [`python/ejemplos`](../python/ejemplos)).
