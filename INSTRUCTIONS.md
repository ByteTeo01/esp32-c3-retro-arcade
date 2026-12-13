# General Instructions

## Components
- ESP32-C3 SuperMini
- OLED 128x64 SSD1306 (4-pin I2C), usually VCC, GND, SCL, SDA
- 5 small tactile push buttons (UP, DOWN, LEFT, RIGHT, ACTION)
- Piezo buzzer (thin)
- Perfboard (55mm x 82mm or bigger)
- Altoids tin can (or one with similar dimensions)
- Electrical tape (insulate the can)
- Solid core wire
- Thin standard wire


### Components (power system for portability)
- TP4056 charging module (WITH PROTECTION)
- Li-Po battery 3.7V (any capacity up to 2000 mAh, make sure it fits)
- Tiny 3-pin switch

## WARNINGS
- **NEVER** power the ESP32 C3 with the battery and USB at the same time. High risk of destroying the board.
- **Do not** let bare wires touch the metal box or any other joint.
- **Make sure** the switch is `OFF` while charging the battery.


## 3. Practical Tips for Beginners (Large Pads & Wiring)

### 1. Creating a Clean Ground Line (`GND`) on Large Perfboard Pads

- Choose **one continuous row of large pads** along the perfboard to serve as the common `GND` line.
- This row will act as the central ground connection for the entire circuit. Connect the following components to it:
  - All 5 buttons (`UP`, `DOWN`, `LEFT`, `RIGHT`, `ACTION`).
  - The `GND` pin of the OLED display.
  - The `GND` pin of the ESP32-C3.
  - The `GND` pin of the buzzer.
  - The `OUT-` terminal of the TP4056 charging module.
- Since all 5 buttons use `INPUT_PULLUP`, one pin of each button must be connected to this common `GND` line.
- Use  solid-core wire or a continuous solder connection to create the ground line. This allows all components to share a single ground connection and keeps the wiring clean and organized.
- **Be careful when soldering:** Avoid creating unintended solder bridges between adjacent pads.

### 2. Insulating the Metal ALTOIDS Case

- The metal case is electrically conductive. If the underside of the perfboard, button pins, or solder joints come into contact with the metal, they may cause short circuits or unexpected behavior.
- **Apply electrical insulation tape** (or a thin insulating sheet) across the entire bottom of the metal case and on the inside of the lid, wherever the OLED display or circuit board might make contact.
- Also, apply electrical insulation tape to the underside of the perfboard before installing it inside the case.

### 3. Preparing the ALTOIDS Case

- **Measure everything first:** Place the OLED display, the perfboard with the buttons, and the ESP32-C3 inside the case (with the power disconnected) to determine the best layout and ensure everything fits comfortably.
- **Test everything before closing the case:** First, use the **Test Buttons** feature to verify that all five buttons work correctly. Check that the display is clear and that no components or solder joints are making unwanted electrical contact with the metal case.
- **Only permanently close the case once everything has been tested and verified.**
- **Remove** the whole build from the box every time you want to charge the battery or reprogram the board.