# oadt-firmware

Firmware for the **Open Auto Diagnostic Tool (OADT)**: an OBD-II diagnostic tool built on a Raspberry Pi Pico 2 (RP2350) and an MCP2515 CAN controller. The tool is operated from a serial terminal on a computer over USB. From the terminal you can read live sensor data, view freeze frame data, and read or clear diagnostic trouble codes (DTCs).

This repository contains the firmware only.

---

## Contents

1. [Requirements](#requirements)
2. [Getting the Code](#getting-the-code)
3. [Building](#building)
4. [Flashing the Pico 2](#flashing-the-pico-2)
5. [Connecting a Serial Terminal](#connecting-a-serial-terminal)
6. [Using the Tool](#using-the-tool)
7. [Pin Configuration](#pin-configuration)
8. [Project Structure](#project-structure)
9. [Troubleshooting](#troubleshooting)
10. [License](#license)

---

## Requirements

### Software

| Tool | Version | Notes |
|---|---|---|
| Pico SDK | 2.3.1 | Installed automatically by the VS Code extension |
| ARM GCC toolchain | 15_2_Rel1 (`arm-none-eabi-gcc`) | Installed automatically by the VS Code extension |
| CMake | 3.13 or newer | |
| Ninja | any recent | |
| Git | any recent | |
| Serial terminal | any VT100-compatible terminal | Examples are in [Connecting a Serial Terminal](#connecting-a-serial-terminal) |

**Recommended:** use [Visual Studio Code](https://code.visualstudio.com/) with the **Raspberry Pi Pico** extension (`raspberry-pi.raspberry-pi-pico`). The extension downloads the SDK, the toolchain, CMake and Ninja into `~/.pico-sdk/`, and this project's `CMakeLists.txt` is already set up to use them.

### Hardware needed to run the firmware

- Raspberry Pi Pico 2, plus a **data-capable** micro-USB cable. Some cables only charge.
- An MCP2515 CAN module wired to the Pico 2 as described in [Pin Configuration](#pin-configuration). Its crystal must be **16 MHz**.
- A CAN bus to talk to: a vehicle's OBD-II port, or an OBD-II/ECU simulator. Vehicles must use OBD-II over CAN (ISO 15765-4) with 11-bit IDs at 500 kbps, which is standard on US vehicles from 2008 on.

---

## Getting the Code

```bash
git clone https://github.com/OpenAutoDiagnosticTool/oadt-firmware.git
cd oadt-firmware
```

---

## Building

### Option A: VS Code (recommended)

1. Install VS Code and the **Raspberry Pi Pico** extension.
2. Open the `oadt-firmware` folder in VS Code (**File → Open Folder**).
3. When the extension asks to import or configure the project, accept. Make sure the board is set to **pico2**.
4. Click **Compile** in the bottom status bar, or run **Raspberry Pi Pico: Compile Project** from the Command Palette.
5. The firmware image is written to `build/oadt_app.uf2`.

### Option B: Command line

This option needs the SDK and tools from the VS Code extension (installed under `~/.pico-sdk/`), or your own install with `PICO_SDK_PATH` set and `arm-none-eabi-gcc` on your `PATH`.

macOS / Linux:

```bash
# If you use the tools installed by the VS Code extension, add them to PATH first.
# The version folders may differ on your machine; check with: ls ~/.pico-sdk/cmake ~/.pico-sdk/ninja
export PATH="$HOME/.pico-sdk/cmake/v4.3.4/bin:$HOME/.pico-sdk/ninja/v1.13.2:$PATH"

cmake -B build -G Ninja
cmake --build build
```

If the build succeeds, the last line of output is `Linking CXX executable oadt_app.elf`, and these files are in `build/`:

| File | Use |
|---|---|
| `oadt_app.uf2` | Drag-and-drop flashing (this is the one you normally need) |
| `oadt_app.elf` | Debugging / flashing with `picotool` or a debug probe |

To rebuild after changing code, run only `cmake --build build`.

---

## Flashing the Pico 2

1. Unplug the Pico 2.
2. Hold the **BOOTSEL** button on the Pico 2 while you plug it into the computer, then release the button.
3. The Pico 2 appears as a USB drive named **RP2350**.
4. Copy `build/oadt_app.uf2` onto that drive.
5. The Pico 2 reboots and runs the firmware, and the drive disappears. Once the firmware is running, the on-board LED stays on.

**Alternative:** in VS Code, click **Run** in the status bar. With `picotool`, run `picotool load -x build/oadt_app.uf2 -f`.

---

## Connecting a Serial Terminal

The firmware runs as a USB serial (CDC) device. Baud rate does not matter over USB, so any value works.

| OS | Port name | Example |
|---|---|---|
| macOS | `/dev/tty.usbmodem*` | `screen /dev/tty.usbmodem* 115200` |
| Linux | `/dev/ttyACM0` | `screen /dev/ttyACM0 115200` (you may need to be in the `dialout` group) |
| Windows | `COMx` (check Device Manager) | PuTTY or Tera Term, connection type *Serial* |

Terminal requirements:

- **VT100/ANSI escape codes** must be supported. Almost every terminal supports them, including macOS Terminal, iTerm2, PuTTY, Tera Term and the VS Code Serial Monitor.
- **The window must be at least 120 characters wide.** The live data screens are two columns of 60 characters each. A narrower window wraps lines and the screen flickers.
- **The window must be tall enough** for all supported PIDs. The number of rows is about the number of supported PIDs divided by 2, plus 5.
- The **Esc** and **Enter** keys must be sent as single characters, which is the default in the terminals above.

To exit `screen`, press `Ctrl+A`, then `K`, then `Y`.

---

## Using the Tool

1. Flash the firmware and plug the Pico 2 into the computer.
2. Connect the CAN side (OBD-II port or simulator). For a vehicle, turn the ignition **ON** (the engine may be running or off).
3. Open the serial terminal. The message `Device connnected successfully! Press any key to continue!` appears.
4. Press any key to open the main menu. Choose options by pressing the key shown in brackets. **Esc** always goes back one level.

### Menu map

```
OADT App (Main Menu)
├── [1] Configuration Menu
│   ├── [1] Change the CAN controller bitrate (500 / 250 / 125 kbps)
│   ├── [2] Read mask/filter registers
│   ├── [3] Manually write an MCP2515 register
│   ├── [4] Manually read an MCP2515 register
│   └── [5] Reset MCP2515
├── [2] Sensor Data Menu
│   ├── [1] Poll PID's
│   │   ├── [1] Poll all supported PID's (live, continuously refreshed)
│   │   └── [2] Poll sensor data only (13 key live engine sensors)
│   ├── [2] Snapshot all supported PID's (one-time reading)
│   └── [3] Show freeze frame data (Mode 2)
├── [3] DTC Handler Menu
│   ├── [1] Read stored DTC's (Mode 3)
│   └── [2] Clear stored DTC's (Mode 4, asks for confirmation)
└── [Esc] Quit program
```

### Sensor data notes

- When you enter the Sensor Data Menu, the tool asks the vehicle which PIDs it supports. Only PIDs that **both** the vehicle and the firmware's parser support are shown.
- While polling: press **S** to pause and resume (snapshot), and **Esc** to stop. The bottom line shows the refresh rate in samples per second and the slowest request latency.
- **Poll sensor data only** shows these PIDs, if the vehicle supports them:
  - Engine load (`0x04`), coolant temperature (`0x05`)
  - Intake manifold pressure (`0x0B`), RPM (`0x0C`), vehicle speed (`0x0D`)
  - Timing advance (`0x0E`), intake air temperature (`0x0F`), MAF air flow (`0x10`)
  - Throttle position (`0x11`), run time since engine start (`0x1F`), fuel tank level (`0x2F`)
  - Accelerator pedal position D (`0x49`), engine oil temperature (`0x5C`)

### DTC notes

- **Read** lists each ECU that replied, with its stored codes (for example `P0455`). Multi-frame replies (ISO-TP) are supported.
- **Clear** turns off the MIL (check engine light) and erases stored codes and freeze frame data on every ECU that accepts the request. If an ECU refuses, the reason is shown (for example *conditions not correct*). Some vehicles only allow clearing with the engine off.

### Status LEDs

| LED | GPIO | Meaning |
|---|---|---|
| On-board LED | default | Firmware is running |
| CAN status (yellow) | 13 | Lights during CAN transmit/receive |
| CAN error (red) | 12 | The last CAN transmit/receive failed. Cleared by the next successful transfer. Reading DTCs never changes this LED, because it detects the end of the ECU replies by waiting for a receive timeout. |

---

## Pin Configuration

Pins are defined at the top of [`src/oadt_app.cpp`](src/oadt_app.cpp). If your wiring is different, change them there and rebuild.

| Signal | Pico 2 GPIO | Connects to |
|---|---|---|
| SPI port | `spi0` | |
| MISO | 16 | MCP2515 SO |
| CS | 17 | MCP2515 CS |
| SCK | 18 | MCP2515 SCK |
| MOSI | 19 | MCP2515 SI |
| INT | 20 | MCP2515 INT |
| RESET | 27 | MCP2515 RESET |
| CAN status LED | 13 | LED (via resistor) |
| CAN error LED | 12 | LED (via resistor) |

Other settings:

- The SPI clock is 5 MHz.
- The MCP2515 oscillator is assumed to be 16 MHz. If your module uses a different crystal, change the `osc_freq` constructor argument in `src/can/MCP2515.h`.
- The CAN bitrate defaults to 500 kbps at startup and can be changed from the Configuration Menu.

---

## Project Structure

```
oadt-firmware/
├── CMakeLists.txt          Build configuration (target: oadt_app, board: pico2)
├── pico_sdk_import.cmake   Locates the Pico SDK
├── documentation/          Design documents (UML class diagram)
├── tests/                  Test cases
└── src/
    ├── oadt_app.cpp        Entry point: pin definitions, object setup, main loop
    ├── can/
    │   ├── CANFrame.h      CAN data frame struct
    │   └── MCP2515.*       MCP2515 SPI driver: init, bitrate, transmit/receive, LEDs
    ├── obd/
    │   └── OBDParser.*     Converts raw OBD bytes to readable text (PIDs, DTCs, NRCs)
    ├── terminal/
    │   └── USB_Terminal.*  USB serial input/output and VT100 screen control
    └── menus/
        ├── Menu.h          Base class for all menus
        ├── MainMenu.*      Top-level menu
        ├── ConfigMenu.*    CAN controller configuration
        ├── SensorMenu.*    Mode 1 (live data) and Mode 2 (freeze frame)
        └── DTCMenu.*       Mode 3 (read DTCs) and Mode 4 (clear DTCs)
```

The firmware is split into layers:

- **Menus** decide what to request and what to display.
- **`OBDParser`** turns response bytes into text.
- **`MCP2515`** sends and receives CAN frames.
- **`USB_Terminal`** handles all user input and output.

All hardware, parser and menu objects are created statically (`constinit`) in `oadt_app.cpp`.

---

## Troubleshooting

| Problem | Fix |
|---|---|
| `CMake was unable to find a build program corresponding to "Ninja"` | Ninja is not on your `PATH`. Add `~/.pico-sdk/ninja/<version>` (see [Option B](#option-b-command-line)) or install Ninja. |
| `PICO_SDK_PATH` / SDK not found | Build with the VS Code extension once (it installs the SDK), or set `PICO_SDK_PATH` to your SDK folder. |
| No **RP2350** drive appears | BOOTSEL must be held **while** plugging in. Try a different cable, since charge-only cables have no data lines. |
| No serial port appears after flashing | Unplug and replug the Pico 2. On Windows, check Device Manager → Ports. |
| Terminal shows nothing | The tool waits until a terminal is connected. Press a key. If you connected before the board finished booting, reconnect. |
| Live data screen flickers or scrolls | Make the terminal window wider (at least 120 characters) and taller. |
| `MCP2515 Chip failed to go into configuration mode!` | Check the SPI wiring and the MCP2515's power. |
| Transmission/reception errors, or red LED on | Check the CAN wiring (CAN-H/CAN-L, termination) and the ignition, and make sure the bitrate matches the bus (vehicles: 500 kbps). |
| Only a few PIDs or none shown | The vehicle doesn't support them, or the parser doesn't decode them yet. Only PIDs supported by both are shown. |

---

## License

This project is licensed under the **GNU General Public License v3.0**. See [LICENSE](LICENSE).
