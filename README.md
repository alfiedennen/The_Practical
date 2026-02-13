# THE PRACTICAL — Lean Build

**A hackable light for a gaffer.**
Built inside a CCT Minuette Fresnel.

![Build photo](images/build-step-19.jpg)

An SK6812 RGBW LED strip controlled by an ESP32-S3, with a web UI on your
phone and an OLED that shows the nearest Lee gel filter equivalent. Six
built-in lighting modes, full RGB colour, custom layered effects, and
saveable presets.

---

## Features

- **Tuneable white** — 2700K to 6500K with square-law dimming
- **Full RGB colour** — hue and saturation controls for any colour
- **Gel equivalents** — OLED shows the nearest Lee filter (e.g. "Full CTO — Lee 204")
- **6 lighting modes** — Utility, Candle, Golden Hour, Sunrise, Storm, Breathe
- **Custom effects** — layer Flicker, Strobe, Breathe, and Drift on any colour
- **Saveable presets** — save and recall any combination of settings from the web UI
- **Physical control** — rotary encoder for intensity, CCT, and mode cycling
- **Phone control** — responsive web UI served by the ESP32 (no internet needed)
- **Brightness boost** — proportional RGBW scaling maximises LED output
- **Settings persist** — survives power cycles via ESP32 NVS flash
- **Works offline** — encoder controls everything if WiFi is unavailable

---

## Shopping List (~£69, all from The Pi Hut)

| # | Part | Price | Link |
|---|------|-------|------|
| 1 | Waveshare ESP32-S3 Dev Board (headers, 8MB) | £9.00 | [thepihut.com](https://thepihut.com/products/waveshare-esp32-s3-development-board) |
| 2 | SK6812 RGBW LED Strip (60 LED/m, 1m) | £12.50 | [thepihut.com](https://thepihut.com/products/flexible-rgbw-natural-white-led-strip-60-led-sk6812) |
| 3 | 0.96" OLED Display (SSD1306, I2C, 128x64) | £5.40 | [thepihut.com](https://thepihut.com/products/0-96-oled-display-module-128x64) |
| 4 | Rotary Encoder + Extras (Adafruit, panel-mount, with knob) | ~£5.00 | [thepihut.com](https://thepihut.com/products/rotary-encoder-extras) |
| 5 | 120-Piece Jumper Bumper Pack (Dupont wires) | £6.00 | [thepihut.com](https://thepihut.com/products/thepihuts-jumper-bumper-pack-120pcs-dupont-wire) |
| 6 | WAGO 221-415 5-Way Lever Connectors (x3) | £3.00 | [thepihut.com](https://thepihut.com/products/snap-action-5-wire-block-connector-12-24-awg-pack-of-3) |
| 7 | Female DC barrel jack to screw terminal adapter | £1.50 | [thepihut.com](https://thepihut.com/products/female-dc-power-adapter-2-1mm-jack-to-screw-terminal-block) |
| 8 | Mean Well 5V 4A PSU (GST25A05, barrel jack) | £22.50 | [thepihut.com](https://thepihut.com/products/mean-well-5v-4a-20w-power-supply-gst25a05-p1j) |

**Total: ~£65-69** (single order, next-day UK delivery)

The Mean Well PSU uses an IEC "kettle lead" input. You almost certainly have
one in a drawer.

---

## Repo Structure

```
ThePracticalLean/          Arduino project folder
  ThePracticalLean.ino     Main firmware
  config.h.example         Configuration template (copy to config.h)
  gels.h                   Lee gel filter lookup table
  webui.h                  Embedded web UI (HTML/CSS/JS)
tools/
  I2CScanner/              I2C address diagnostic sketch
  ButtonTest/              Encoder/button test sketch
  compile.bat              Windows CLI build script
  find_esp.ps1             Network scanner for ESP32
  read_serial.ps1          Serial monitor (PowerShell)
images/                    Build photos
BUILD_GUIDE.md             Step-by-step build walkthrough
```

---

## Quick Start

1. Install [Arduino IDE 2.x](https://www.arduino.cc/en/software)
2. Add ESP32 board support (see [BUILD_GUIDE.md](BUILD_GUIDE.md#phase-1-software-setup-do-this-first))
3. Install libraries: **NeoPixelBus** by Makuna, **Adafruit SSD1306**, **ArduinoJson**
4. Copy `ThePracticalLean/config.h.example` to `ThePracticalLean/config.h`
5. Edit `config.h` — set your WiFi SSID/password and LED count
6. Board: **ESP32S3 Dev Module**, USB CDC On Boot: **Enabled**
7. Upload

See [BUILD_GUIDE.md](BUILD_GUIDE.md) for a detailed novice-friendly walkthrough.

---

## About the Encoder

The Adafruit encoder is a proper panel-mount unit, not a PCB module
like the KY-040. It has a threaded bushing for clean mounting, a soft-touch
D-shaft knob, and a built-in push button. It's a passive device — no VCC
pin needed. The ESP32's internal pull-up resistors do all the work.

### Encoder Pin Layout

```
  Side A (3 pins):          Side B (2 pins):
  +---+---+---+            +---+---+
  | A | C | B |            | 1 | 2 |
  +---+---+---+            +---+---+
  CLK GND  DT              SW  SW
                            COM  NO
```

- **A** = CLK (channel A output)
- **C** = Common (connect to GND)
- **B** = DT (channel B output)
- **1** = Switch common (connect to GND)
- **2** = Switch normally-open (the button signal)

---

## Wiring

```
  ENCODER (Adafruit panel-mount)
  ===============================
  Side A:
    Pin A  (CLK) -- dupont --> ESP32 GPIO 4
    Pin C  (COM) -- dupont --+
    Pin B  (DT)  -- dupont --+-- ESP32 GPIO 5
                             |
  Side B:                    |
    Pin 1  (SW COM) - dupont +-- all commons to GND Wago
    Pin 2  (SW NO)  -- dupont -- ESP32 GPIO 6


  OLED DISPLAY (SSD1306 I2C, 4-pin header)
  =========================================
    VCC ---- ESP32 3V3
    GND ---- GND Wago
    SCL ---- ESP32 GPIO 2
    SDA ---- ESP32 GPIO 1

    ! Check the pin order on YOUR display! Some OLEDs have
    GND-VCC-SCL-SDA, others VCC-GND-SDA-SCL. Match the
    silkscreen labels printed on the board, not position.


  LED STRIP (SK6812 RGBW, 3 connections)
  =======================================
    5V  ---- PSU 5V+ Wago  <-- NOT through the ESP32!
    GND ---- PSU GND Wago
    DIN ---- ESP32 GPIO 8


  POWER DISTRIBUTION (via Wago 221 5-way connectors)
  ===================================================

  5V+ Wago:
    Port 1 <- PSU + wire (from screw terminal)
    Port 2 -> LED strip 5V (red wire)
    Port 3 -> ESP32 VIN pin

  GND Wago:
    Port 1 <- PSU - wire (from screw terminal)
    Port 2 -> LED strip GND (white wire)
    Port 3 -> ESP32 GND pin
    Port 4 -> Encoder commons (Pin C + Pin 1)
    Port 5 -> OLED GND

  3.3V (from ESP32 3V3 pin):
    -> OLED VCC only
```

### Connection Summary

| ESP32 Pin | Goes to | Wire colour suggestion |
|-----------|---------|----------------------|
| GPIO 1 | OLED SDA | blue |
| GPIO 2 | OLED SCL | yellow |
| GPIO 4 | Encoder Pin A (CLK) | green |
| GPIO 5 | Encoder Pin B (DT) | white |
| GPIO 6 | Encoder Pin 2 (SW NO) | orange |
| GPIO 8 | LED Strip DIN | brown |
| VIN (5V) | 5V+ Wago | red |
| GND | GND Wago | black |
| 3V3 | OLED VCC | red (short) |

**Total: 9 dupont wires + 2 bare wires from screw terminal to Wago.**

---

## Controls

### Physical (Encoder)

| Action | Function |
|--------|----------|
| Rotate | Adjust intensity (or CCT in CCT mode) |
| Click | Cycle mode: Utility > Candle > Golden Hr > Sunrise > Storm > Breathe |
| Hold 1.5s | Toggle encoder between intensity and CCT adjust |
| Double-click | Toggle power on/off |

The OLED shows **[CCT]** or **[INT]** in the bottom-left to indicate the
current encoder mode.

### Web UI (Phone)

Navigate to `http://the-practical.local` (or the IP shown on the OLED).

Two tabs:
- **Controls** — power, intensity, CCT with quick presets (Tungsten/Fluoro/Daylight),
  hue/saturation colour wheel, mode buttons (tap to activate, tap again to deactivate),
  custom effect sliders (Flicker, Strobe, Breathe, Drift, Speed), live gel display
- **Presets** — save/load/delete any combination of settings

Add to your phone's home screen for app-like access (PWA meta tags included).

---

## Lighting Modes

| Mode | What it does |
|------|-------------|
| **Utility** | Tuneable white 2700K-6500K with optional RGB colour. OLED shows gel equivalent. |
| **Candle** | Multi-layer organic flicker with draft gusts. No two frames alike. |
| **Golden Hr** | Slow drift through 2200K-3500K with pink tint. Magic hour in a box. |
| **Sunrise** | Full cycle 1800K-5600K-1800K with horizon boost at dawn. |
| **Storm** | Dark blue-grey base with stochastic lightning flashes. |
| **Breathe** | Slow pulsing colour wave with per-pixel phase offset. |

In Utility mode (no built-in mode active), you can layer custom effects:
- **Flicker** — organic candle-like variation per LED
- **Strobe** — random bright flashes
- **Breathe** — smooth sinusoidal pulsing
- **Drift** — CCT wanders over time

Combine these with hue/saturation for things like ambulance lights (red + strobe),
neon signs (green, full saturation), or warm flickering firelight.

---

## Troubleshooting

| Symptom | Fix |
|---------|-----|
| OLED dark | Check VCC/GND aren't swapped. Check SDA on GPIO 1, SCL on GPIO 2 |
| Encoder turns, nothing happens | Swap GPIO 4 and GPIO 5 in wiring or config.h |
| Encoder click doesn't work | Check Pin 1 (SW common) reaches GND |
| LEDs don't light | Check WAGO levers are clicked. Check DIN on INPUT end of strip |
| LEDs light but wrong count | Update NUM_LEDS in config.h, re-upload |
| WiFi won't connect | ESP32 only supports **2.4GHz**. Check SSID/password in config.h (case-sensitive) |
| Can't reach .local address | Use the IP shown on OLED instead |
| USB port not showing | Try a different USB-C cable (data cable, not charge-only) |
| Encoder direction reversed | Swap ENC_CLK and ENC_DT values in config.h |

---

## Future Hacking

The lean build is the foundation. Everything below plugs in without changing
existing wiring:

- **Second encoder** — wire to GPIO 7, 15, 16
- **DMX input** — add MAX485 module + XLR socket
- **MQTT / Home Assistant** — add PubSubClient library + config
- **Sound-reactive mode** — INMP441 I2S mic on dupont wires
- **Better LEDs** — swap strip for high-CRI tuneable-white COB
- **Art-Net / sACN** — network DMX over WiFi
- **Multiple units** — build more, different hostnames, control via HA

---

## License

MIT. See [LICENSE](LICENSE).

---

*CRI: ~80 - she deserves better and she knows it*
