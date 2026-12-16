# TCLab ICARO – Temperature Control Lab Arduino Shield

Arduino UNO shield for **system identification and temperature control** experiments, designed from scratch in **KiCad** for the **ICARO research group** at Politécnico Colombiano Jaime Isaza Cadavid.

Based on the *TCLAB-2* specification by Jairo Espinosa (Universidad Nacional de Colombia), inspired by the original TCLab from BYU / APMonitor.

![Top view](tclab-top.jpg)

## ⚙️ Features
- **2 heaters:** TIP41C power transistors driven by PWM (they act as switch and heat source)
- **3 temperature sensors:** LM35 (heater 1, heater 2 and ambient)
- **Current sensing:** 1 Ω shunt per heater + LM358 dual op-amp
- **Power:** external 12 V input for the heaters, Arduino powered by USB (common GND)
- **Indicators:** power and heater LEDs
- **Arduino UNO shield format**, with heatsinks on both transistors

## 📌 Pin mapping
| Signal | Arduino pin |
|---|---|
| Heater 1 (PWM) | D5 |
| Heater 2 (PWM) | D3 |
| Current heater 1 | A2 |
| Current heater 2 | A3 |
| LM35 sensors | A0, A1, A4 |
| Indicator LED | D9 |

## 🛠️ Design & manufacturing
- Schematic and PCB layout in **KiCad** (DRC: 0 errors, 0 warnings)
- Manufactured by **JLCPCB** (batch of 20 boards), assembled by hand

![Angle view](tclab-angle.jpg)
![Headers detail](tclab-pins.jpg)

## 🔄 Next revision
- Add reverse-polarity protection (1N5819 Schottky diode) on the 12 V input
- Add +/− polarity marking on the power connector silkscreen

## 🙏 Credits
Firmware based on the course material by Prof. Mauricio Velásquez Montoya (Politécnico Colombiano Jaime Isaza Cadavid), adapted for Arduino UNO R4 WiFi.

---
*Code and KiCad files coming soon.*
