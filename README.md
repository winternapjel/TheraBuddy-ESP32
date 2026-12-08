# TheraBuddy (ESP32 Therapeutic Companion Hardware & Firmware)

Embedded hardware and PlatformIO firmware for **TheraBuddy**, an ESP32-based interactive therapeutic companion doll designed for emotional regulation and sensory comfort. The system integrates closed-loop thermal therapy, dual-channel audio playback with priority arbitration, voice recording/playback, and tactile squishy-pad controls on a custom KiCad PCB.

---

## System Subsystems

1. **Warm Hug Therapy (Closed-Loop Thermal Control):**
   - Drives a heating element via an IRLZ44N logic-level N-channel MOSFET using 1 kHz 8-bit PWM (`GPIO21`, 78% active duty cycle).
   - Monitors pad temperature every 500 ms with a 10 kOhm NTC thermistor (B3950) voltage divider on `GPIO35` (12-bit ADC, 4-sample averaging, Steinhart-Hart beta conversion).
   - Regulates temperature within a **36°C to 38°C hysteresis band** to prevent rapid switching, paired with a **15-minute auto-off timer**.
   - **Dual-Layer Thermal Safety:** Independent **50°C firmware hard cutoff** layered underneath a **73°C physical thermal fuse** in series with the heater.
2. **Emotion Audio Feedback (High-Priority DFPlayer Channel):**
   - Four tactile emotion buttons (`Happy`, `Sad`, `Afraid`, `Angry`) trigger MP3 tracks from `/01/` on a DFPlayer Mini module over UART2 (`9600 bps`).
   - Always holds highest priority on the single-channel DFPlayer and immediately interrupts background music.
3. **Music Therapy via Tactile Squishy Pads (Low-Priority DFPlayer Channel):**
   - Four limb-mounted squishy pads (left/right hands and feet) trigger soothing tracks from `/02/`.
   - Ignored while an emotion track is actively playing; state returns to idle 80 ms after the DFPlayer `BUSY` pin goes HIGH.
4. **Voice Comfort (Independent ISD1820 Channel):**
   - Dedicated hardware audio channel using an ISD1820 voice recorder/playback IC with its own speaker, completely independent of the DFPlayer audio state.
   - Supports hold-to-record (with 20 s software/hardware cutoff), non-blocking pulse-triggered playback (`PinPulse` helper), and quick erase.

---

## Architecture Overview

```mermaid
flowchart TD
    subgraph Inputs["User & Sensor Inputs"]
        WH["Warm Hug Button\n(GPIO13)"]
        NTC["NTC 10k B3950\n(GPIO35 / ADC1)"]
        EMO["4x Emotion Buttons\n(GPIO26, 25, 33, 32)"]
        SQ["4x Squishy Pads\n(GPIO34, 36, 39, 2)"]
        VC["Voice Controls\n(Rec/Play/Del: GPIO22, 23, 19)"]
    end

    MCU["ESP32-WROOM-32\n(NodeMCU-32S)\nNon-blocking State Machines"]

    subgraph Outputs["Actuators & Audio"]
        MOS["IRLZ44N MOSFET + 73°C Fuse\nHeater PWM (GPIO21)"]
        DFP["DFPlayer Mini (UART2)\nAudio Priority: Emotion > Music"]
        ISD["ISD1820 Voice Module\nIndependent Speaker (GPIO5, 18)"]
    end

    WH --> MCU
    NTC --> MCU
    EMO --> MCU
    SQ --> MCU
    VC --> MCU

    MCU -- "1 kHz PWM\n36-38°C Hysteresis" --> MOS
    MCU -- "UART2 (GPIO16/17)\nBUSY (GPIO4)" --> DFP
    MCU -- "REC / PLYE" --> ISD
```

---

## Repository Structure

```text
TheraBuddy-ESP32/
├── firmware/                  # PlatformIO project (espressif32 @ 6.5.0)
│   ├── platformio.ini         # Pinned ESP32 platform & DFRobotDFPlayerMini dep
│   ├── include/
│   │   ├── config.h           # Complete GPIO map, NTC constants, thermal & audio limits
│   │   ├── DebouncedButton.h  # Non-blocking 30 ms software debouncer
│   │   └── PinPulse.h         # Non-blocking timed pulse generator (ISD1820 PLAY)
│   └── src/
│       └── main.cpp           # Main loop, thermal hysteresis, audio priority arbiter
├── hardware/
│   ├── kicad/                 # Custom KiCad schematic, PCB layout, and 3D STEP model
│   │   ├── BONEKATHERRA.kicad_pro
│   │   ├── BONEKATHERRA.kicad_sch
│   │   ├── BONEKATHERRA.kicad_pcb
│   │   └── BONEKATHERRA.step
│   └── fab-plots/             # Exported copper & silkscreen fabrication PDFs
└── README.md
```

---

## GPIO Allocation & Hardware Safety Notes

| Subsystem | Signal | ESP32 GPIO | Hardware / PCB Requirement |
| :--- | :--- | :--- | :--- |
| **DFPlayer Mini** | RX2 / TX2 | `GPIO16` / `GPIO17` | 1 kOhm series resistor on ESP32 TX to DFPlayer RX |
| **DFPlayer Mini** | BUSY | `GPIO4` | Active LOW when playing; 10 kOhm pull-up on PCB |
| **ISD1820** | REC / PLAY | `GPIO5` / `GPIO18` | Active LOW record; 120 ms LOW pulse to play |
| **Warm Hug** | Heater PWM | `GPIO21` | Drives IRLZ44N gate via 100 Ohm series resistor |
| **Warm Hug** | NTC Thermistor | `GPIO35` | `ADC1_CH7` (10 kOhm divider, safe with WiFi/BT) |
| **Warm Hug** | Toggle Button | `GPIO13` | Internal pull-up |
| **Emotion Buttons** | Happy / Sad / Afraid / Angry | `GPIO26, 25, 33, 32` | Internal pull-up |
| **Voice Buttons** | Rec / Play / Delete | `GPIO22, 23, 19` | Internal pull-up |
| **Squishy Pads** | Hands & Right Foot | `GPIO34, 36, 39` | **Input-only pins: external 10 kOhm pull-up to 3.3 V mandatory on PCB** |
| **Squishy Pads** | Left Foot | `GPIO2` | Internal pull-up (shares onboard LED, harmless) |

### Critical Hardware Constraints
- **External Pull-Ups on Input-Only Pins:** `GPIO34`, `GPIO36`, and `GPIO39` have no internal pull-up resistors in silicon. The PCB includes mandatory 10 kOhm external pull-ups to 3.3 V; firmware cannot compensate if omitted.
- **Strapping & Flash Pin Protection:** `GPIO0`, `GPIO1`, `GPIO3` (boot/UART0), `GPIO6` to `GPIO11` (internal SPI flash), and `GPIO12` (`MTDI`, boot voltage strapping pin) are deliberately left unconnected.
- **Pinned Platform Version:** `platformio.ini` pins `espressif32 @ 6.5.0` to preserve the classic `ledcSetup()` / `ledcAttachPin()` API used in `setupHeater()`. Upgrading to 7.x+ requires migrating to the ESP-IDF 5 LEDC API.
- **Independent Thermal Protection:** Never bypass the physical 73°C thermal fuse. The 50°C firmware cutoff is a redundant safety layer, not a replacement for hardware protection.

---

## MicroSD Card Layout (DFPlayer Mini)

Format the microSD card as **FAT32** with two-digit folder names and three-digit track names:

```text
/01/001.mp3   # Emotion: Happy (Senang)
/01/002.mp3   # Emotion: Sad (Sedih)
/01/003.mp3   # Emotion: Afraid (Takut)
/01/004.mp3   # Emotion: Angry (Marah)

/02/001.mp3   # Music: Right Hand
/02/002.mp3   # Music: Left Hand
/02/003.mp3   # Music: Right Foot
/02/004.mp3   # Music: Left Foot
```

Remove hidden OS metadata files (`Thumbs.db`, `.DS_Store`) before inserting the card.

---

## Build & Flash

1. Install [PlatformIO](https://platformio.org/) (VS Code extension or CLI).
2. Compile and upload from `firmware/`:
   ```bash
   cd firmware
   pio run --target upload
   pio device monitor -b 115200
   ```
3. Verified build footprint on `nodemcu-32s`: **RAM 6.7%**, **Flash 21.4%**.
