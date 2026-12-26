# SMART DEFENSE SYSTEM 2027

**Lifehackstogo · SMART LAB 2027 · ESP32 educational sensor demo**

A tabletop electronics project demonstrating light-dependent positioning of an ultrasonic sensor, a separate light alarm, and a live smartphone dashboard over Wi-Fi.

The project has two independent modes. In light-follow mode, the alarm and ultrasonic readings are paused. In alarm mode, the buzzer and LEDs provide a harmless light-warning demonstration; the ultrasonic sensor scans independently. No projectile, launcher, or external activation mechanism is part of this project.

## Features

- Two LDR light sensors with ambient-light calibration
- SG90 servo carrying an HC-SR04 ultrasonic sensor
- Light-follow demonstration (left, center, right)
- Independent ultrasonic sweep and distance monitoring
- Four status LEDs and an audible light alarm
- 5-second manual alarm test and reset
- Local Wi-Fi dashboard with live sensor readings and angle display

## Files

| File | Purpose |
| --- | --- |
| [SMART_DEFENSE_SYSTEM_2027_V5.ino](SMART_DEFENSE_SYSTEM_2027_V5.ino) | Tested V5 Arduino sketch, including the complete embedded web interface |
| [WIRING_DIAGRAM.png](WIRING_DIAGRAM.png) | Wiring diagram for the demonstrated prototype |
| [README.md](README.md) | Project documentation |

No separate `webpage.h` file is needed.

## Components

- ESP32 Dev Module
- 2 × LDR
- 2 × 10 kΩ resistors (LDR dividers)
- SG90 servo (5 V)
- HC-SR04 ultrasonic sensor
- 10 kΩ and 15 kΩ resistors for the ultrasonic ECHO voltage divider
- 4 × LEDs: green, orange, red and yellow
- 4 × 330 Ω LED resistors
- BC140 NPN transistor, 1 kΩ base resistor, 10 kΩ base pull-down resistor
- 5 V active buzzer (flyback diode if magnetic)
- Regulated 5 V supply for the peripherals, breadboard and jumper wires

## Wiring diagram

![SMART DEFENSE SYSTEM 2027 wiring diagram](WIRING_DIAGRAM.png)

The ESP32 uses 3.3 V logic. The HC-SR04 ECHO output must not be connected directly to the ESP32 input. Use the divider shown in the diagram. Keep all grounds common, and power the servo and 5 V peripherals from an adequately rated regulated supply.

## Status indicators

| LED | Function |
| --- | --- |
| Green | Ready |
| Orange | Light detected |
| Red | Light alarm or manual alarm test |
| Yellow | Manual demo complete |

## Software setup

1. Install the ESP32 board support in the Arduino IDE.
2. Install the **ESP32Servo** library. WiFi and WebServer are included with the ESP32 Arduino board support.
3. Open `SMART_DEFENSE_SYSTEM_2027_V5.ino` in the Arduino IDE, using a sketch folder of the same name if prompted.
4. Select **ESP32 Dev Module**, the correct serial port, and upload the sketch.
5. On startup, allow the sensors to calibrate under normal room lighting.

## Smartphone dashboard

Connect to the ESP32's local Wi-Fi access point and open `http://192.168.4.1` in your phone browser.

- Network: `Lifehackstogo-Defense`
- Default demonstration password: `12345678`

The project runs locally; an internet connection is not required. The password in the unmodified V5 sketch is a public demonstration default; choose a different password for personal use.

The web interface contains **LIGHT FOLLOW**, **ALARM MODE**, a room-light calibration button, live LDR values, a sensor-angle graphic and status indicators.

## Notes

- This repository documents the harmless tabletop prototype shown in the Lifehackstogo video.
- The displayed sensor angle is the commanded position, not a measured absolute angle.
- Ultrasonic measurements depend on the surface and range of the reflecting object. The display is a sensor-sweep illustration, not a real radar system.
- V5 is the exact Arduino sketch used in the demonstration, with the web interface embedded in the same file.

**Lifehackstogo | SMART LAB 2027**
