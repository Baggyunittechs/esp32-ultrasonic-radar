<p align="center">
  <!-- Replace the src path below with your project logo (e.g., assets/logo.png or a URL) -->
  <img src="assets/logo.png" alt="ESP32 Ultrasonic Radar Logo" width="160" />
</p>

<h1 align="center">ESP32 Ultrasonic Radar</h1>

<p align="center">
  <em>A servo-swept ultrasonic radar with a live OLED scope, fading target blips and a buzzer alert, built on the ESP32.</em>
</p>

<p align="center">
  <a href="LICENSE"><img alt="License" src="https://img.shields.io/badge/license-see%20LICENSE-blue.svg" /></a>
  <img alt="Platform" src="https://img.shields.io/badge/platform-ESP32-red.svg" />
  <img alt="Framework" src="https://img.shields.io/badge/framework-Arduino-00979D.svg" />
  <img alt="Build" src="https://img.shields.io/badge/build-PlatformIO-orange.svg" />
  <img alt="Simulator" src="https://img.shields.io/badge/simulator-Wokwi-green.svg" />
  <img alt="Language" src="https://img.shields.io/badge/language-C%2B%2B-00599C.svg" />
</p>

---

## Table of Contents

1. [About](#about)
2. [Features](#features)
3. [Hardware and Voltage Caution](#hardware-and-voltage-caution-33v-vs-5v)
4. [Requirements](#requirements)
5. [Pin and Wiring Map](#pin-and-wiring-map)
6. [Repository Layout](#repository-layout)
7. [Running in Wokwi](#running-in-wokwi)
8. [Flashing a Physical ESP32 Without VS Code](#flashing-a-physical-esp32-without-vs-code)
9. [Serial Output](#serial-output)
10. [License](#license)

---

## About

This repository contains the C++ firmware, simulation diagram, and build configuration for an ultrasonic sweep radar built on the ESP32 platform.

The firmware sweeps a servo motor across a forward arc, measures range with an ultrasonic sensor, renders a radar scope with lingering target blips on an OLED display, reports status on the screen and serial console, and sounds a buzzer alert when an object is detected within range.

It is structured to support both **Wokwi simulation** (no physical hardware required) and **direct flashing onto physical ESP32 hardware**.

---

## Features

* Servo sweep across a forward arc, driven from GPIO 18
* HC-SR04 ultrasonic range measurement
* 128x64 SSD1306 OLED radar scope with lingering, fading target blips
* On-screen angle readout (top-left) and `CLEAR` / `OBSTACLE` status (top-right)
* Buzzer alert whenever an object is within range
* Live angle, distance, and status logging over serial at 115200 baud
* Built-in simulated passing obstacle for testing without a real target
* Runs in the Wokwi simulator or on real hardware

---

## HARDWARE AND VOLTAGE CAUTION (3.3V VS. 5V)

> [!WARNING]
> ESP32 GPIO pins operate at **3.3V logic** and are **NOT 5V tolerant**.

* **Do NOT** connect a 5V signal directly to an ESP32 GPIO input pin. On physical hardware, an HC-SR04 powered from 5V can output a 5V pulse on its `ECHO` pin. Use a voltage divider (for example, 1k ohm in series between `ECHO` and `GPIO 17`, and 2k ohm from `GPIO 17` to `GND`) to bring the signal down to roughly 3.3V.
* **Do NOT** power the 3.3V OLED module from a 5V rail unless your specific breakout board includes an onboard regulator rated for 5V input.
* Servo motors draw current spikes during movement. If a servo shares a weak power rail with the ESP32, voltage drops or resets can occur. Use an appropriate 5V supply for the servo and tie all `GND` connections together across the ESP32, external power supply, servo, ultrasonic sensor, OLED, and buzzer.
* Check `SIMULATE_PASSING_OBSTACLE` in `src/main.cpp` before flashing physical hardware. When set to `true`, distance readings are simulated in firmware for testing rather than read purely from the ultrasonic echo pin.

---

## Requirements

### Hardware (for physical builds)

* ESP32 development board (configured for `esp32dev` in `platformio.ini`)
* SG90 (or compatible hobby) micro servo motor
* HC-SR04 ultrasonic distance sensor
* SSD1306 128x64 I2C OLED display module (address `0x3C`)
* Piezo / active / passive buzzer
* Resistors for a 5V-to-3.3V `ECHO` voltage divider (if running the HC-SR04 at 5V)
* Jumper wires, breadboard, and a power supply

### Software and Tools

| Use case | What you need |
| :--- | :--- |
| Wokwi simulation in VS Code | Visual Studio Code, the Wokwi extension, and PlatformIO Core (`pio`) |
| Flashing pre-compiled binaries without VS Code | Python 3 and `esptool` (`pip install esptool`), plus a USB-to-serial driver (such as CP210x or CH340) if your board requires one |
| Building from source | PlatformIO Core (`pio`) or the Arduino/ESP32 toolchain |

### Firmware Libraries (`platformio.ini`)

* `adafruit/Adafruit GFX Library`
* `adafruit/Adafruit SSD1306`
* `madhephaestus/ESP32Servo`

---

## Pin and Wiring Map

| Source / Component | Pin / Signal | Target / Component | Pin / Signal | Notes |
| :--- | :--- | :--- | :--- | :--- |
| ESP32 | `GPIO 18` | Servo Motor | `PWM` / Signal | 50 Hz servo control signal |
| ESP32 | `GPIO 5` | HC-SR04 | `TRIG` | 10 us ultrasonic trigger pulse output |
| HC-SR04 | `ECHO` | ESP32 | `GPIO 17` | Use a 5V-to-3.3V voltage divider on physical hardware |
| ESP32 | `GPIO 21` (`SDA`) | SSD1306 OLED | `SDA` | I2C data line |
| ESP32 | `GPIO 22` (`SCL`) | SSD1306 OLED | `SCL` | I2C clock line (OLED address `0x3C`) |
| ESP32 | `GPIO 27` | Buzzer | `+` / Signal | Tone output when an obstacle is within range |
| Common Ground | `GND` | ESP32, Servo, HC-SR04, OLED, Buzzer | `GND` | Tie all grounds together |
| Power Supply | `3V3` / `5V` | OLED, HC-SR04, Servo | `VCC` / `5V` | Match each device's rated voltage; watch 3.3V vs. 5V limits |

---

## Repository Layout

```text
.
├── src/
│   └── main.cpp          # Sweep loop, ultrasonic range reading, blip persistence, OLED drawing, buzzer alert
├── diagram.json          # Wokwi circuit components and wire connections
├── platformio.ini        # PlatformIO board, Arduino framework, library dependencies, serial baud rate
├── wokwi.toml            # Wokwi simulator firmware and ELF paths
├── LICENSE               # Project license file
└── README.md
```

---

## Running in Wokwi

1. Clone or download this repository to your machine:

   ```bash
   git clone https://github.com/Baggyunittechs/esp32-ultrasonic-radar.git
   cd esp32-ultrasonic-radar
   ```

2. Open the project folder in Visual Studio Code:

   ```bash
   code
   ```

3. Install the **Wokwi for VS Code** extension and verify PlatformIO Core is installed and working in your terminal:

   ```bash
   pio --version
   ```

4. Check `diagram.json`, `platformio.ini`, and `wokwi.toml` in the project root to make sure pin numbers and build output paths match.

5. Compile the firmware from the VS Code terminal:

   ```bash
   pio run
   ```

6. Wait for the build to finish successfully and confirm that `.pio/build/esp32dev/.bin` was generated.

7. Open the VS Code Command Palette (`Ctrl+Shift+P` or `F1`), type **Wokwi: Start Simulator**, and press Enter.

8. Watch the simulation:
   * The servo sweeps across its arc
   * The top-left angle readout updates, and the top-right shows `CLEAR` or `OBSTACLE`
   * A fading blip trail appears on the radar scope
   * The buzzer sounds on detection
   * Serial output streams at 115200 baud

> [!TIP]
> To test with live or manual ultrasonic distance changes in Wokwi instead of the built-in simulated pass, set `SIMULATE_PASSING_OBSTACLE` to `false` in `src/main.cpp`, run `pio run` again, and adjust the HC-SR04 distance control in the simulator.

---

## Flashing a Physical ESP32 Without VS Code

You can flash a pre-built firmware binary downloaded from GitHub Releases directly to an ESP32 board using `esptool`, without installing VS Code or PlatformIO.

1. Go to the **Releases** section of this repository on GitHub, open the target release, and download `esp32-ultrasonic-radar-v1.0.0.bin` from the release assets.

2. Install `esptool` using Python/pip:

   ```bash
   pip install esptool
   ```

3. Wire your hardware according to the [Pin and Wiring Map](#pin-and-wiring-map), respecting the 3.3V logic limit on ESP32 GPIO pins and common grounding.

4. Connect the ESP32 to your computer via USB and identify its serial port:

   | OS | Typical port |
   | :--- | :--- |
   | Linux | `/dev/ttyUSB0` or `/dev/ttyACM0` |
   | Windows | `COM3`, `COM4`, etc., listed under *Ports (COM & LPT)* in Device Manager |
   | macOS | `/dev/cu.usbserial-*` or `/dev/cu.SLAB_USBtoUART` |

   > On Linux, make sure your user account has read/write permission on the device, for example by being in the `dialout` group on Debian, Ubuntu, and Zorin.

5. Flash `esp32-ultrasonic-radar-v1.0.0.bin` to the application partition offset (`0x10000` for standard ESP32 partition layouts; adjust the address if flashing a full merged image starting at `0x0`):

   ```bash
     esptool --port /dev/ttyUSB0 write_flash 0x10000 esp32-ultrasonic-radar-v1.0.0.bin
   ```

   Replace `/dev/ttyUSB0` with your actual serial port, and `esp32-ultrasonic-radar-v1.0.0.bin` with the path to the downloaded file if it is not in your current directory.

6. If uploading does not start automatically, hold down the **BOOT** button on the ESP32, run the flash command, and release **BOOT** once flashing begins.

---

## Serial Output

Open a serial monitor at **115200 baud** to inspect live angle, distance, and status logs. Any of these work:

```bash
pio device monitor -b 115200
```

```bash
screen /dev/ttyUSB0 115200
```

Or use any other serial terminal of your choice.

---

## License

This project is distributed under the terms of the license in the [LICENSE](LICENSE) file.
