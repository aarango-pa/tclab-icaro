# 5. Solución de problemas

| Síntoma | Causa probable | Qué hacer |
|---|---|---|
| Python no encuentra el Arduino | Cable USB solo de carga, driver, otro programa usando el puerto | Prueba otro cable. Pasa el puerto a mano: `TCLab2(port="COM5")`. Cierra el Monitor Serie y otros programas. |
| `Sin respuesta a 'VER'` o la gráfica no muestra datos | Está cargado otro sketch (por ejemplo, el firmware base cuando usas el programa de la prueba 03, o al revés) | Sube el sketch que corresponde. La prueba 03 manda una línea `D,...` por segundo sin pedirla; el firmware base solo responde a comandos. |
| `La placa respondio '...'. Carga el firmware` | El Arduino no tiene el firmware base | Sube `firmware/TCLAB2_firmware`. |
| Un calentador no enciende **ni su LED** | Shunt de 1 Ω de ese canal quemado (abierto): R1 es el calentador 2 y R7 el calentador 1 | Mide el shunt: debe dar ≈ 1 Ω. Cámbialo por 1 Ω de 1/2 W o más. Comprueba el TIP41C con el multímetro en modo diodo. |
| El LED prende, pero la corriente es 0 mA con 12 V | Sin 12 V, transistor sin contacto o mal soldado, R2/R6 | Revisa los 12 V en J3 y las soldaduras del TIP41C. |
| El LED no prende (con 12 V o sin ellos) | LED al revés (el cátodo va al pad cuadrado), resistencia de 470 Ω abierta, pin sin contacto | Verifica el LED en modo diodo. |
| Un sensor no sube cuando enciendo "su" calentador | Sensor desconectado, pin equivocado o calentador sin corriente | Corre la prueba 2 y revisa [01_la_planta.md](01_la_planta.md). |
| La corriente en conducción casi no cambia con `Q` | Es lo normal: el transistor conduce a corriente fija y solo cambia el ciclo útil | Mira la **corriente promedio** de la prueba 03. |
| Un pico aislado de temperatura (decenas o cientos de °C) y a veces corte | Ruido del PWM acoplado al ADC en una lectura | Es esperable. El firmware ya exige 0.5 s seguidos por encima de 80 °C antes de cortar. Aleja los cables de señal de los de potencia. |
| El sensor 3 (ambiente) sube un poco cuando arranca el PWM | El mismo ruido de PWM | Normal: ≈ 1.5 °C. |
| Los sensores marcan 40 a 55 °C al empezar | La planta aún está caliente de la prueba anterior | Espera a que se enfríe (varios minutos) antes de un escalón. |
| `SobreTemperatura` | Se superó `T_MAX` (75 °C por defecto) | Baja `Q` o espera a que se enfríe. |
| El resultado no coincide con el de otra placa o el de un compañero | `P`, la fuente o la ventilación son distintos | Compara con el mismo `P`, 12 V exactos y sin corrientes de aire. |
| Calentadores calientes sin que el programa corra | El programa terminó de golpe con un calentador encendido (el firmware no tiene temporizador) | Abre el Monitor Serie, envía `X`; o desconecta los 12 V. |
| La placa huele a quemado o sale humo | Polaridad invertida, shunt de 1/4 W | Desconecta de inmediato los 12 V y revisa [02_seguridad.md](02_seguridad.md). |

## Notas de ensamblaje

- Los LED D1 y D2 están en espejo en la placa. Confirma la polaridad con la serigrafía: el cátodo (pata
  corta, lado plano del LED) va en el pad cuadrado.
- Si el cuerpo de una resistencia shunt más grande no cabe en los pads, déjale las patas largas y móntala
  un poco elevada.
- Los LM35 se leen con la referencia de 5 V; el firmware no usa `AREF`.
