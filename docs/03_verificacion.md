# 3. Verificar tu placa

Antes de hacer experimentos, comprueba que todo está bien armado. Las pruebas son sketches de Arduino:
cárgalos desde el Arduino IDE (después tendrás que volver a subir el firmware base).

Cierra siempre el Monitor Serie antes de correr un programa de Python: si queda abierto, ocupa el puerto.

## Prueba 1: calentadores y LEDs (`pruebas/01_verificar_calentadores`)

Abre el Monitor Serie a **115200** con **Nueva línea** y envía una letra:

| Letra | Qué hace | Condición |
|---|---|---|
| `a` | Calentador 1 (D3) al 100 % durante 4 s | **Solo con los 12 V desconectados** |
| `b` | Calentador 1 con PWM 39 % durante 4 s | 12 V conectados |
| `c` | Calentador 2 (D5) al 100 % durante 4 s | **Solo con los 12 V desconectados** |
| `d` | Calentador 2 con PWM 39 % durante 4 s | 12 V conectados |
| `0` | Apaga todo | |
| `s` | Lee una vez corrientes y temperaturas | |

`a` y `c` sirven para medir 5 V en el pin D3 o D5 y ver el LED sin energía en los calentadores. Con 12 V
conectados pasaría una corriente fija por el shunt y se quemaría uno de 1/4 W; por eso el sketch se apaga
solo si con `a` o `c` ve más de 300 mA.

**Cómo leer el resultado:**

| Lo que ves | Qué significa |
|---|---|
| LED prende y `I` > 100 mA con 12 V | El calentador funciona. |
| LED prende, pero `I` = 0 mA con 12 V | El pin funciona y el transistor no conduce: revisa los 12 V, R2/R6 y la soldadura del TIP41C. |
| El LED no prende | Revisa la polaridad del LED (el cátodo va al pad cuadrado), su resistencia de 470 Ω y el contacto del pin del Arduino. |
| Ni LED ni corriente | Mide el shunt de ese canal (ver [05_problemas.md](05_problemas.md)). |

## Prueba 2: sensor de cada calentador (`pruebas/02_verificar_sensores`)

Envía `G` para empezar (dura ≈ 2.5 min; `X` aborta). Calienta cada calentador por turnos y mira qué sensor
sube.

Debe salir **calentador 1 con sensor 1**, **calentador 2 con sensor 2** y el **sensor 3 sin cambio**.

## Prueba 3: verificación completa con gráficas (`pruebas/03_verificacion_completa`)

1. Carga `03_verificacion_completa.ino` y **cierra el Monitor Serie**.
2. Conecta los 12 V (revisa la polaridad).
3. `python -m pip install pyserial matplotlib` y corre `verificacion_completa.py`.
4. Mueve los deslizadores de cada calentador (0 a 100 %; aquí **100 % = PWM 130**).

Verás en vivo la temperatura de los 3 sensores, la corriente promedio de cada calentador y el PWM aplicado.
El panel de la derecha dice qué funciona.

| Qué debes ver | Valor típico |
|---|---|
| Comunicación | OK |
| Corriente en conducción (Q ≥ 10 %) | 0.65 a 0.8 A: "corriente: OK" |
| Corriente promedio | Sube con el deslizador (≈ corriente en conducción × ciclo útil) |
| Sensor del calentador | Sube ≥ 0.5 °C en 40 s: "responde" |
| Sensor 3 | Se mantiene cerca del ambiente |

Al cerrar la ventana se apagan los calentadores y se guardan `verificacion.csv` y `verificacion.png`.

Si algo no sale como se espera, ve a [05_problemas.md](05_problemas.md).
