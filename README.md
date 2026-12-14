# Xiaozhi Dual-Node Architecture

Distributed dual-node voice AI, cyberdeck peripheral hub, and ESP-NOW rover control system spanning a Waveshare ESP32-S3-Zero acoustic/HID edge node, a Raspberry Pi 4B local bridge (`xiaozhi-pi`), and a Lubuntu i3 workbench hub (`xiaozhi-workbench`) federated via MCP over WebSocket.

![ESP-IDF](https://img.shields.io/badge/ESP--IDF-v5.1%2B-blue)
![Python](https://img.shields.io/badge/Python-3.10%2B-3776AB)
![FastAPI](https://img.shields.io/badge/FastAPI-0.110%2B-009688)
![C++20](https://img.shields.io/badge/C%2B%2B20-SDL2%20%2F%20libcamera-005998)

## Demo

<!-- TODO: Add demo.gif or hardware photo here -->

## System Architecture

```mermaid
flowchart LR
    subgraph S3["Waveshare ESP32-S3-Zero (Edge Node)"]
        MIC["INMP441 / ICS-43434 I2S Mic (16 kHz Mono)"]
        UI["ST7735S 0.96in LCD + 16-LED Ring + Haptic"]
        IN["Joystick + Scroll Encoder + 3 CLI Btns + PTT"]
        WN["esp-sr WakeNet + TinyUSB Composite"]
        MIC --> WN
        IN --> WN
        WN --> UI
    end

    subgraph PIA["Raspberry Pi 4B - Node A (xiaozhi-pi)"]
        HID["hid_wake_daemon.py (evdev + CDC)"]
        AGENT["xiaozhi_pi_agent.py (:8765)"]
        DIRECT["pi_direct_daemon.py (PCF8574T + SPI6 + PWM)"]
        CAM["imx519_cam_gui (SDL2 + libcamera, UDP :8086)"]
        FAN["pi_fan_pwm.py (GPIO 21)"]
        HID -->|"ws://127.0.0.1:8765/ws/xiaozhi"| AGENT
        HID -->|"UDP :8086"| CAM
        HID <-->|"UDP :8085 / :8090"| AGENT
        DIRECT -->|"HTTP :8765"| AGENT
    end

    subgraph HUB["Workbench Hub - Node B (192.168.0.111)"]
        NGINX["Nginx (/ws/xiaozhi-peer, 192.168.0.0/24)"]
        MCP["xiaozhi_federation_mcp.py (:8000)"]
        DB["SQLite (federation_memory.db)"]
        NGINX --> MCP --> DB
    end

    ROVER["Mecanum Rover (ESP32-C3 / RP2040)"]
    CLOUD["Cloud Providers (Groq Whisper / Gemini / Groq / Grok)"]

    WN <-->|"USB-C: TinyUSB HID + CDC (/dev/ttyS3Zero) + RNDIS (usb0)"| HID
    WN <-->|"ESP-NOW (0xA7 12B rover_pkt_t)"| ROVER
    AGENT <-->|"MCP JSON-RPC 2.0 + 1920B Audio Frames"| NGINX
    AGENT -->|"HTTPS (shared/providers)"| CLOUD
```

- **Non-exclusive USB HID + CDC split**: The ESP32-S3-Zero enumerates as a TinyUSB composite device (`VID 0x303A`). WakeNet and PTT emit `Ctrl+Shift+Alt+W` / `P` over HID, read non-exclusively by `hid_wake_daemon.py` via `evdev` so normal keyboard/mouse/scroll events still reach the desktop compositor, while 16 kHz / 60 ms (960-sample, 1920-byte) PCM audio and 12-byte `0xA7` rover packets travel over USB CDC (`/dev/ttyS3Zero`).
- **Strict Pi 4B CGroup Memory Budgets**: `xiaozhi-pi.service` is constrained to `MemoryHigh=380M` / `MemoryMax=450M` (`Nice=-5`) and `pi-direct-peripherals.service` to `MemoryHigh=96M` / `MemoryMax=140M`, paired with a 2048 MB swapfile (`CONF_SWAPSIZE=2048`) to prevent OOM on the 2 GB Raspberry Pi 4B.
- **DPI-Safe SPI6 TX-Only & PCF8574T Expansion**: A custom device-tree overlay (`spi6-txonly.dts`) binds `spidev6.0` strictly to `GPIO 20` (`MOSI`) and `GPIO 21` (`SCLK`) with a dummy `cs-gpios` on `GPIO 43` so 4.3" DPI display pins (`GPIO 18`/`19`) stay untouched. ST7735S `DC`/`RST` and 4 active-LOW buttons share a PCF8574T (`0x20`) on I2C1 alongside GT911 touch.
- **MCP-over-WebSocket Federation & Multi-Provider Failover**: Node A and Node B communicate over `/ws/xiaozhi-peer` behind a LAN-restricted Nginx proxy (`192.168.0.0/24`), persisting shared memory and dialogue turns in `federation_memory.db` while `shared/providers` fails over automatically across Gemini (`gemini-2.5-flash` -> backup key), Groq (`llama-3.3-70b-versatile`), and xAI Grok (`grok-2-latest`).

## Hardware & Tech Stack

### Hardware Components

| Component | Role | Interface / Notes |
| :--- | :--- | :--- |
| **Waveshare ESP32-S3-Zero** | Edge acoustic, HID, & ESP-NOW node | Dual-core LX7 @ 240 MHz, 4 MB Flash, 2 MB PSRAM; native USB PHY (`GPIO 19`/`20`) |
| **INMP441 / ICS-43434** | Single mono MEMS microphone | I2S0 RX (`GPIO 4`/`5`/`6`), 16 kHz, 32-bit slot -> 16-bit PCM (`512` samples/read) |
| **ST7735S 0.96" IPS (S3)** | Edge status & mode display (160x80) | SPI2 / FSPI (`GPIO 11`-`13`, `15`, `16`), `BLK` tied to 3.3V |
| **Cyberdeck Controls (S3)** | Joystick, scroll wheel, buttons, ringlight, haptics | ADC1 (`GPIO 2`/`3`), encoder (`GPIO 7`/`9`), 3 CLI btns (`GPIO 38`/`39`/`14`), PTT (`GPIO 0`/`1`), 16-LED ring (`GPIO 10`), haptic (`GPIO 8` @ 15 kHz LEDC), onboard WS2812 (`GPIO 21`) |
| **Raspberry Pi 4B (Node A)** | Local voice bridge & peripheral host (2 GB RAM) | IP `192.168.0.106` / `192.168.0.112`; runs `xiaozhi-pi`, `s3-hid-wake`, `pi-direct-peripherals`, `pi-fan-pwm` |
| **Pi 4B Direct Peripherals** | Local deck UI, ringlight, fan, & optics | PCF8574T (`0x20` I2C1), ST7735S (`spidev6.0` @ 8 MHz), 16-LED WS2812B (`GPIO 13`), MP3302 backlight (`GPIO 12` @ 500 Hz), fan (`GPIO 21` @ 250 Hz), Arducam IMX519 (`libcamera`) |
| **Lubuntu i3 Hub (Node B)** | Master workbench federation hub (4 GB RAM) | IP `192.168.0.111`; hosts `xiaozhi_federation_mcp.py` (`:8000`), Nginx (`:80`), `federation_memory.db` |

### Software Stack

- **Firmware (`firmware/esp32-s3-zero`)**: ESP-IDF v5.1+, `esp-sr` (WakeNet), `esp_tinyusb` (HID + CDC + RNDIS), `led_strip` (RMT), `esp_driver_i2s`, `esp_driver_ledc`, `esp_driver_spi`, `esp_adc`, `esp_wifi` / ESP-NOW.
- **Node A (`nodes/pi4b-bridge`)**: Python (`FastAPI`, `uvicorn`, `websockets`, `evdev`, `pyserial-asyncio`, `smbus2`, `spidev`, `rpi-ws281x`, `Pillow`, `numpy`, `psutil`, `lgpio`), C++20 (`imx519_cam_gui` using `libcamera`, `SDL2`, `SDL2_ttf`), `systemd`, `udev`.
- **Node B & Shared (`federation/workbench-bridge`, `shared/providers`)**: Python (`FastAPI`, `uvicorn`, `websockets`, `sqlite3`, `httpx`, `aiohttp`, `pyyaml`), Nginx reverse proxy, Groq Whisper (`whisper-large-v3-turbo`), Google Gemini, Groq Llama, xAI Grok.

## Key Features

- **On-Device WakeNet + Hardware PTT**: `esp-sr` WakeNet and parallel tactile PTT (`GPIO 0`/`1`) trigger non-blocking TinyUSB HID hotkeys and stream 16 kHz mono 60 ms (960-sample) PCM frames over `/dev/ttyS3Zero` to `xiaozhi_pi_agent.py`.
- **Multi-Scenario Cyberdeck Mapping**: Long-pressing `BTN_C` (`GPIO 14`) cycles `NAV MOUSE`, `AGY CLI`, and `ROVER CTL` modes; `BTN_B` (`GPIO 39`) acts as global `Enter`, while `BTN_A`/`BTN_B`/`BTN_C` adapt per scenario with 15 kHz LEDC haptic feedback (`GPIO 8`) and ST7735S visual confirmation.
- **ESP-NOW Rover & IMX519 Focus Bridges**: `usb_hid_trigger.c` transmits 12-byte `0xA7` `rover_pkt_t` drive/E-stop packets over ESP-NOW and relays `rover_telem_packet_t` telemetry to UDP `8090`, while rotary encoder detents adjust Arducam IMX519 focus (`0.20 dpt/detent`) over UDP `8086`.
- **Conflict-Free Pi 4B Direct Peripheral Daemon**: `pi_direct_daemon.py` polls PCF8574T (`0x20`) inputs, renders a 6-page ST7735S dashboard (`PI STATS`, `BLT 4.3"`, `KEYMAP`, `CAM+LED`, `AI AGENT`, `NET+SVC`) over TX-only `spidev6.0`, drives 16 WS2812B LEDs on `GPIO 13`, and controls active-LOW MP3302 display dimming on `GPIO 12`.
- **MCP Federation & Hot-Swappable LLM/ASR Routing**: `xiaozhi_federation_mcp.py` implements `ask_peer_xiaozhi`, `sync_shared_memory`, `agent_dialogue_mode`, and `get_node_telemetry` over JSON-RPC 2.0 WebSocket; `shared/providers` supports voice-triggered switching (`switch brain to grok` / `gemini` / `groq`) and automatic 429 key/provider failover.

## Project Structure

```text
xiaozhi_dual_architecture/
├── DEPLOYMENT_RUNBOOK.md                 # End-to-end provisioning & ops runbook
├── firmware/
│   └── esp32-s3-zero/                    # ESP-IDF v5.1+ project (esp32_s3_zero_acoustic_node)
│       ├── CMakeLists.txt
│       ├── partitions.csv
│       ├── sdkconfig.defaults
│       ├── flash_s3.ps1                  # Windows flash helper
│       ├── include/                      # board_pins.h (_Static_assert guards), module headers
│       ├── main/CMakeLists.txt
│       └── src/                          # main.c, audio_capture.c, wake_engine.c, usb_hid_trigger.c,
│                                         # hardware_controls.c, haptics_engine.c, ringlight_driver.c,
│                                         # st7735_driver.c, display_manager.c, button_manager.c, ws2812_animations.c
├── nodes/
│   └── pi4b-bridge/                      # Node A (Raspberry Pi 4B) daemons, overlays, & camera GUI
│       ├── xiaozhi_pi_agent.py           # FastAPI + WebSocket voice agent (:8765)
│       ├── hid_wake_daemon.py            # Non-exclusive evdev HID + USB CDC + UDP (:8085/:8086/:8090)
│       ├── pi_direct_daemon.py           # PCF8574T + SPI6 ST7735S + WS2812B + MP3302 backlight
│       ├── pi_pcf8574_bus.py             # Thread-safe PCF8574T (0x20) I2C1 driver
│       ├── pi_st7735_stats.py            # 6-page 160x80 ST7735S renderer (/dev/spidev6.0)
│       ├── pi_ringlight_pwm.py           # 16-LED WS2812B driver (GPIO 13, PWM0_1)
│       ├── pi_fan_pwm.py                 # Thermal PWM fan controller (GPIO 21, 250 Hz)
│       ├── pi_deck_control.py            # Deck control utility & .desktop launcher
│       ├── ptt_overlay_widget.py         # Non-blocking desktop PTT overlay
│       ├── settings_gui.py               # Pi settings UI
│       ├── overlays/spi6-txonly.dts      # TX-only SPI6 overlay (GPIO 20/21, dummy CS GPIO 43)
│       ├── imx519_cam_gui/               # C++20 SDL2 + libcamera GUI (UDP :8086 focus listener)
│       ├── fw/                           # Prebuilt ESP32-S3-Zero binaries
│       ├── setup_pi4b.sh                 # Swap, udev, apt, venv, & systemd installer
│       ├── 99-esp32-s3-zero.rules        # udev rules for VID 0x303A (HID, /dev/ttyS3Zero, usb0)
│       ├── *.service                     # xiaozhi-pi, s3-hid-wake, pi-direct-peripherals, pi-fan-pwm
│       ├── requirements.txt
│       └── test_pi4b_bridge.py
├── federation/
│   └── workbench-bridge/                 # Node B (Lubuntu i3 Master Hub)
│       ├── xiaozhi_federation_mcp.py     # FastAPI + MCP JSON-RPC 2.0 WebSocket server (:8000)
│       ├── nginx_xiaozhi_federation.conf # LAN-restricted (/ws/xiaozhi-peer, /api/federation/) proxy
│       ├── federation_memory.db          # SQLite persistence (shared_memory, dialogue_history, telemetry_logs)
│       └── test_federation.py
├── shared/
│   └── providers/                        # Unified ASR & Multi-LLM router
│       ├── .env.example                  # API keys & node host template
│       ├── config.template.yaml          # Routing & voice brain-switcher patterns
│       ├── config_loader.py
│       ├── asr_whisper_router.py
│       ├── llm_router.py
│       └── test_providers.py
├── blog_megaseries/                      # Documentation/article build & audit scripts
└── backups/                              # Pi 4B system backup archives
```

## Getting Started

### Prerequisites

- **Firmware**: ESP-IDF v5.1 or v5.2 (`idf.py` toolchain sourced).
- **Node A (Raspberry Pi 4B)**: Raspberry Pi OS / Debian Bookworm+, Python 3.10+, `libcamera-dev`, `libsdl2-dev`, `libsdl2-ttf-dev` (for `imx519_cam_gui`).
- **Node B (Workbench Hub)**: Python 3.10+, `nginx`, `fastapi`, `uvicorn`, `websockets`, `psutil`.

### 1. Clone & Configure Environment

```bash
git clone https://github.com/ayushdubeyji/xiaozhi-dual-architecture.git
cd xiaozhi-dual-architecture
cp shared/providers/.env.example shared/providers/.env
```

Edit `shared/providers/.env` with your credentials (never commit `.env`):

| Variable | Purpose | Default / Example |
| :--- | :--- | :--- |
| `GROQ_API_KEY` | Groq Cloud LLM & Whisper API key | — |
| `GEMINI_API_KEY` | Primary Google Gemini API key | — |
| `GEMINI_BACKUP_API_KEY` | Failover Gemini API key on HTTP 429 | — |
| `XAI_GROK_API_KEY` | xAI Grok API key | — |
| `WHISPER_API_KEY` | Whisper ASR key (Groq or OpenAI) | — |
| `WHISPER_BASE_URL` | Whisper OpenAI-compatible base URL | `https://api.groq.com/openai/v1` |
| `WHISPER_MODEL` | Whisper model identifier | `whisper-large-v3-turbo` |
| `OPENAI_API_KEY` | Optional OpenAI fallback key | — |
| `OPENAI_BASE_URL` | OpenAI API base URL | `https://api.openai.com/v1` |
| `S3_WIFI_SSID` / `S3_WIFI_PASS` | Emergency RNDIS Wi-Fi credentials | `Ayush` / `YOUR_WIFI_PASSWORD` |
| `WORKBENCH_HOST` / `PI_HOST` | Node B & Node A LAN IPs | `192.168.0.111` / `192.168.0.112` |

### 2. Build & Flash ESP32-S3-Zero Firmware

```bash
. $HOME/esp/esp-idf/export.sh
cd firmware/esp32-s3-zero
idf.py set-target esp32s3
idf.py reconfigure
idf.py build
# Hold BOOT (GPIO 0), tap RESET, release BOOT:
idf.py -p /dev/ttyACM0 flash monitor
```

On Windows PowerShell, `firmware/esp32-s3-zero/flash_s3.ps1` wraps the flash step; on the Pi 4B, `nodes/pi4b-bridge/s3_flash.sh` flashes the prebuilt images in `nodes/pi4b-bridge/fw/`.

### 3. Provision & Run Node A (Raspberry Pi 4B)

```bash
cd nodes/pi4b-bridge
chmod +x setup_pi4b.sh
sudo ./setup_pi4b.sh
pip install -r requirements.txt
```

Compile the SPI6 TX-only overlay and IMX519 camera GUI if using direct Pi peripherals:

```bash
dtc -@ -I dts -O dtb -o /boot/firmware/overlays/spi6-txonly.dtbo overlays/spi6-txonly.dts
cd imx519_cam_gui && ./build.sh
```

Enable the systemd services:

```bash
sudo cp s3-hid-wake.service xiaozhi-pi.service pi-direct-peripherals.service pi-fan-pwm.service /etc/systemd/system/
sudo systemctl daemon-reload
sudo systemctl enable --now s3-hid-wake.service xiaozhi-pi.service pi-direct-peripherals.service pi-fan-pwm.service
```

### 4. Run Node B (Workbench Hub)

```bash
sudo cp federation/workbench-bridge/nginx_xiaozhi_federation.conf /etc/nginx/sites-available/xiaozhi-federation.conf
sudo ln -sf /etc/nginx/sites-available/xiaozhi-federation.conf /etc/nginx/sites-enabled/
sudo nginx -t && sudo systemctl reload nginx

cd federation/workbench-bridge
python3 -m venv venv && source venv/bin/activate
pip install fastapi uvicorn websockets psutil
python3 xiaozhi_federation_mcp.py --role server --node-id xiaozhi-workbench --port 8000
```

## Pinout / API / Configuration Reference

### ESP32-S3-Zero Pinout (`firmware/esp32-s3-zero/include/board_pins.h`)

| Peripheral | Signal | GPIO | Notes |
| :--- | :--- | :--- | :--- |
| **Native USB PHY** | `USB_DM` / `USB_DP` | `19` / `20` | TinyUSB composite (HID + CDC + RNDIS) |
| **Onboard WS2812** | `DATA` | `21` | RMT backend status LED |
| **16-LED Ringlight** | `DI` | `10` | 5V powered, 16 addressable RGB LEDs |
| **I2S MEMS Mic** | `BCLK` / `WS` / `DIN` | `4` / `5` / `6` | Mono Left (`L/R` to GND), 16 kHz, 32-bit slot |
| **PTT / Shared Click** | `PTT_BOOT` / `PTT_EXT` | `0` / `1` | Active LOW w/ pull-up; `GP1` parallels joystick SW & encoder SW |
| **Analog Joystick** | `VRx` / `VRy` | `2` / `3` | `ADC1_CH1` / `ADC1_CH2` (Wi-Fi safe) |
| **Scroll Encoder** | `CLK` (A) / `DT` (B) | `7` / `9` | Quadrature phase inputs w/ pull-up |
| **Haptic Motor** | `PWM` | `8` | 15 kHz 8-bit LEDC PWM |
| **ST7735S 0.96" LCD** | `SCK` / `MOSI` / `DC` / `CS` / `RST` | `13` / `12` / `11` / `15` / `16` | SPI2 / FSPI (160x80), `BLK` tied to 3.3V |
| **3 CLI Buttons** | `BTN_A` / `BTN_B` / `BTN_C` | `38` / `39` / `14` | Vertical tactile buttons, active LOW to GND |
| **Ripped Pad Guard** | `BOARD_PIN_RIPPED_UNUSED` | `17` | Isolated by `_Static_assert` — never assign |

### Raspberry Pi 4B Direct Peripherals & PCF8574T (`0x20`)

| Interface / Device | Pin / Bit | Function | Notes |
| :--- | :--- | :--- | :--- |
| **PCF8574T (I2C1 `0x20`)** | `P0` / `P1` / `P2` | Encoder `CLK` / `DT` / `SW` | Active-LOW inputs (`INPUT_MASK = 0x5F`) |
| **PCF8574T (I2C1 `0x20`)** | `P4` / `P3` / `P6` | `BTN_A` (Back) / `BTN_B` (Enter) / `BTN_C` (Right-Click/Mode) | Active-LOW inputs |
| **PCF8574T (I2C1 `0x20`)** | `P5` / `P7` | ST7735S `DC` / `RST` | Outputs; shares I2C1 with GT911 touch |
| **SPI6 TX-Only (`/dev/spidev6.0`)** | `GPIO 20` / `21` | `MOSI` / `SCLK` | 8 MHz; dummy CS on `GPIO 43` |
| **16-LED Ringlight** | `GPIO 13` (Pin 33) | WS2812B `PWM0_1` Channel 1 | 800 kHz, DMA 10 (`rpi-ws281x`) |
| **4.3" Display Backlight** | `GPIO 12` | MP3302 active-LOW PWM | 500 Hz via `lgpio` |
| **Thermal PWM Fan** | `GPIO 21` (Pin 40) | Fan MOSFET / PWM | 250 Hz via `lgpio`, hysteresis 40°C–68°C |

### HTTP, WebSocket & UDP Endpoints

| Service | Protocol / Port | Endpoint / Path | Purpose |
| :--- | :--- | :--- | :--- |
| **Node A (`xiaozhi_pi_agent.py`)** | HTTP `:8765` | `GET /health`, `GET /api/status` | Node health, state, RSS MB, & utterance count |
| **Node A (`xiaozhi_pi_agent.py`)** | HTTP `:8765` | `POST /api/trigger`, `POST /api/rover/cmd` | Wake/PTT trigger & rover command dispatch |
| **Node A (`xiaozhi_pi_agent.py`)** | WS `:8765` | `/ws/xiaozhi` | Audio & wake event stream from `hid_wake_daemon.py` |
| **Node B (`xiaozhi_federation_mcp.py`)** | HTTP `:8000` | `GET /health`, `GET /api/federation/memory`, `GET /api/federation/dialogue/{session_id}` | Federation health & SQLite memory/dialogue queries |
| **Node B (`xiaozhi_federation_mcp.py`)** | WS `:8000` | `/ws/xiaozhi-peer` | MCP JSON-RPC 2.0 (`ask_peer_xiaozhi`, `sync_shared_memory`, `agent_dialogue_mode`, `get_node_telemetry`) |
| **Bridge / Camera UDP** | UDP `:8085` / `:8086` / `:8090` | Localhost (`127.0.0.1`) | `8085`: Rover `0xA7` commands; `8086`: IMX519 focus steps; `8090`: Rover telemetry |

## Challenges Solved & Lessons Learned

- **SPI6 vs. 4.3" DPI Display Pin Conflict on Pi 4B**: Enabling standard `spi6` claims `GPIO 18` (`CE0`) and `GPIO 19` (`MISO`), corrupting the 4.3" DPI display (`GREEN[6]`/`GREEN[7]`). `overlays/spi6-txonly.dts` restricts `spi6_pins` to `GPIO 20`/`21` with a dummy `cs-gpios` on `GPIO 43`, while `pi_pcf8574_bus.py` drives ST7735S `DC` and `RST` over I2C1 (`0x20`).
- **Non-Exclusive USB HID Monitoring**: Exclusively grabbing the ESP32-S3 TinyUSB HID node blocks desktop keystrokes and scroll wheel events from reaching the compositor. `hid_wake_daemon.py` opens the `evdev` device non-exclusively to intercept only `Ctrl+Shift+Alt+W`/`P` while letting normal HID reports pass through.
- **Compile-Time Pin Collision & Ripped Pad Isolation**: `board_pins.h` enforces `_Static_assert` checks across every peripheral bus and permanently isolates `GPIO 17` (`BOARD_PIN_RIPPED_UNUSED`) to prevent accidental assignment to a damaged pad.

## Author

- Website: [ayushdubey.tech](https://ayushdubey.tech)
- GitHub: [@ayushdubeyji](https://github.com/ayushdubeyji)

---

> **Current Status / Roadmap**: Active hardware development is on the single-mic + ST7735S + cyberdeck control layout in `firmware/esp32-s3-zero/include/board_pins.h` and `nodes/pi4b-bridge/pi_direct_daemon.py`. Note that `DEPLOYMENT_RUNBOOK.md` still references an earlier dual-INMP441 / reserved-SPI2 wiring revision and will be aligned in a follow-up update.
