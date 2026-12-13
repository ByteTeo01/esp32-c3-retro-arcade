# ESP32-C3 SuperMini Retro Arcade (SSD1306 I2C)

A portable retro gaming console powered by the **ESP32-C3 SuperMini**, featuring a **128x64 SSD1306 OLED display (4-pin I2C)**, **5 buttons**, and a **buzzer**. Designed to fit inside a ALTOIDS-style metal candy tin, making it a compact DIY handheld arcade console.

## Contents

- **Snake**
- **Tetris**
- **Galaga**
- **Pac-Man**
- **Sound / Mute (Silent Mode)**
- **Test Buttons** (button functionality testing)

## Required Components

- 1x **ESP32-C3 SuperMini**
- 1x **128x64 SSD1306 OLED Display (4-pin I2C)** (`VCC`, `GND`, `SCL`, `SDA`)
- 5x Push Buttons (`UP`, `DOWN`, `LEFT`, `RIGHT`, `ACTION`)
- 1x Buzzer
- 1x Perfboard (prototype board)
- 1x **ALTOIDS-style metal candy tin** (or a similarly sized enclosure)
- Electrical insulation tape (essential for metal enclosures!)
- Thin wires and a soldering iron
- **Optional for portable operation:** LiPo battery (with a protection/charging circuit) + 1x ON/OFF switch

## Pin Connections

| Component | Pin | ESP32-C3 |
| :--- | :--- | :--- |
| OLED | SDA | GPIO 8 |
| OLED | SCL | GPIO 9 |
| OLED | VCC | 3V3 |
| OLED | GND | GND |
| Button | UP | GPIO 6 |
| Button | DOWN | GPIO 5 |
| Button | LEFT | GPIO 10 |
| Button | RIGHT | GPIO 20 |
| Button | ACTION | GPIO 21 |
| Audio | Buzzer | GPIO 2 |

> Each button is connected between its corresponding GPIO pin and `GND`. The firmware uses `INPUT_PULLUP`.

## Portable Power: Battery & ON/OFF Switch

1. **Install an ON/OFF switch on the battery's power line:** Connect the switch in series with the battery's power supply, before it reaches the rest of the circuit. The exact connection point (5V or 3.3V) depends on your power-management circuit.
2. **Avoid using multiple power sources simultaneously:** Do not leave the battery switch ON while connecting USB to a computer or charger unless your power circuit explicitly supports simultaneous USB and battery operation. Turn the switch OFF before connecting USB.
3. **Insulate the battery and solder joints properly:** The LiPo battery must never be compressed, punctured, or allowed to touch exposed solder joints or the metal walls of the ALTOIDS case. Place insulating material between the battery, circuit board, and metal enclosure.
4. **Watch for signs of overheating or battery damage:** If the battery ever swells, develops an unusual smell, or becomes excessively hot, stop using the device immediately. Disconnect USB power if safe to do so and keep away from the battery.

## Assembly & Insulation Tips for the ALTOIDS Enclosure

1. **Create a common GND line on the perfboard:** Use one row of large pads as the shared `GND` connection. Connect all five buttons, the OLED's `GND`, the ESP32-C3's `GND`, the buzzer's `GND`, and the TP4056 module's `OUT-` terminal to this common ground line. This keeps the wiring clean and organized.
2. **Insulate everything properly:** Since the ALTOIDS tin is made of metal, apply electrical insulation tape (or a thin insulating sheet) to the inside of the enclosure and underneath the perfboard to prevent accidental short circuits.
3. **Test before closing the enclosure:** Upload the firmware and test the **Test Buttons** feature and all games while the enclosure is still open. Make sure every button works correctly, the display is clearly visible, and no components come into contact with the metal case. Close the enclosure only after everything has been tested and verified.

## Uploading the Firmware (Arduino IDE)

1. Install the **U8g2** library through the Arduino IDE Library Manager.
2. Select **ESP32C3 Dev Module** as the target board. Enable **USB CDC On Boot** if necessary.
3. Upload `esp32-c3-ssd1306-retro-arcade.ino`.