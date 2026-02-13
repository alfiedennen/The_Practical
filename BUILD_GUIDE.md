# BUILD GUIDE — The Practical (Lean Build)

A step-by-step guide for someone who hasn't done this before.
We bench-test first (everything loose on the table), then house it in the Minuette.

**Diagnostic sketches:** If you get stuck, the `tools/` folder has `I2CScanner`
(finds your OLED address) and `ButtonTest` (checks encoder wiring).

---

## PHASE 1: Software Setup (Do This First)

Before touching any wires, get the software side working.

### Step 1.1 — Install Arduino IDE

Download and install Arduino IDE 2.x from https://www.arduino.cc/en/software

### Step 1.2 — Add ESP32 Board Support

1. Open Arduino IDE
2. Go to **File → Preferences**
3. In "Additional Board Manager URLs" paste:
   ```
   https://espressif.github.io/arduino-esp32/package_esp32_index.json
   ```
4. Click OK
5. Go to **Tools → Board → Board Manager**
6. Search for "esp32"
7. Install **esp32 by Espressif Systems** (this takes a few minutes)

### Step 1.3 — Install Libraries

Go to **Sketch → Include Library → Manage Libraries** and install these three:

1. Search "NeoPixelBus" → install **NeoPixelBus by Makuna**
2. Search "Adafruit SSD1306" → install **Adafruit SSD1306** (say Yes to install
   Adafruit GFX and Adafruit BusIO when prompted)
3. Search "ArduinoJson" → install **ArduinoJson by Benoit Blanchon**

### Step 1.4 — Test the Board Alone

1. Take the ESP32-S3 out of its anti-static bag
2. Plug it into your computer with a USB-C cable
3. In Arduino IDE, go to **Tools → Board** and select **ESP32S3 Dev Module**
4. Go to **Tools → USB CDC On Boot** and set it to **Enabled**
5. Go to **Tools → Port** and select the port that appeared (on Mac it looks
   like /dev/cu.usbmodem..., on Windows it's COMx)
6. Go to **File → Examples → 01.Basics → Blink**
7. Click the Upload button (→ arrow)
8. Wait for "Done uploading"
9. The onboard LED should blink. If it does, your toolchain works.

**If the port doesn't appear:** try a different USB-C cable. Some cables are
charge-only and don't carry data. The cable that came with a phone usually works.

---

## PHASE 2: Edit Config

### Step 2.1 — Open the Project

1. Open the `ThePracticalLean` folder in Arduino IDE
   (File → Open → navigate to ThePracticalLean/ThePracticalLean.ino)
2. You should see tabs for: ThePracticalLean, config.h, gels.h, webui.h

**First time only:** If you don't see a `config.h` tab, you need to create it:
1. Find the file `config.h.example` in the ThePracticalLean folder
2. Copy it and rename the copy to `config.h`
3. Re-open the project in Arduino IDE

### Step 2.2 — Set Your WiFi

Click the `config.h` tab and change these two lines:

```cpp
#define WIFI_SSID       "YOUR_WIFI_SSID"       // ← your actual WiFi name
#define WIFI_PASSWORD   "YOUR_WIFI_PASSWORD"    // ← your actual WiFi password
```

Both are case-sensitive. Leave the quote marks.

**Important:** The ESP32 only supports **2.4GHz** WiFi. If your router has
separate 2.4GHz and 5GHz networks, use the 2.4GHz one.

### Step 2.3 — Leave NUM_LEDS for Now

We'll come back to set `NUM_LEDS` after cutting the strip. Leave it at 30.

---

## PHASE 3: Bench Test — Board + OLED

We're going to connect one thing at a time and test each.

### What You Need for This Step

- ESP32-S3 (already plugged into USB)
- OLED display (the tiny screen)
- 4× female-to-female dupont wires

### Step 3.1 — Identify OLED Pins

Look at the silkscreen printing on your OLED module. It has 4 pins.
Read the labels carefully — the order varies between manufacturers.

Common orders are:
- GND, VCC, SCL, SDA
- VCC, GND, SDA, SCL

**Write down your specific pin order before connecting anything.**

### Step 3.2 — Connect OLED to ESP32

Using female-to-female dupont wires, connect:

| OLED Pin | ESP32 Pin | Notes |
|----------|-----------|-------|
| VCC | 3V3 | The 3.3V output pin on the ESP32 |
| GND | GND | Any GND pin on the ESP32 |
| SDA | GPIO 1 | Check your board's pin labelling |
| SCL | GPIO 2 | Check your board's pin labelling |

The Waveshare ESP32-S3 board has pin labels printed on it. Look for "1" and "2"
on one side.

### Step 3.3 — Flash and Test

1. Make sure the board is still set to ESP32S3 Dev Module
2. Click Upload (→ arrow)
3. Wait for "Done uploading"
4. The OLED should show "THE PRACTICAL / for a gaffer" then try to connect WiFi

**If the OLED stays dark:**
- Check you haven't swapped VCC and GND (this is the most common mistake)
- Check SDA is on GPIO 1, SCL is on GPIO 2
- Try pressing the tiny RESET button on the ESP32

---

## PHASE 4: Bench Test — Add the Encoder

### Step 4.1 — Understand the Encoder

The Adafruit encoder has **two sides with pins**:

```
  Side A (3 pins):          Side B (2 pins):
  ┌───┬───┬───┐            ┌───┬───┐
  │ A │ C │ B │            │ 1 │ 2 │
  └───┴───┴───┘            └───┴───┘
```

Look at the encoder from the back (pins facing you):
- **Side A** has 3 pins in a row — these are the rotation pins
- **Side B** has 2 pins in a row — these are the push button

It also has wide metal tabs on the sides — **ignore these**, they're for
PCB mounting.

The middle pin on Side A (C) is the common/ground for the rotation.
Pin 1 on Side B is the common/ground for the button.

### Step 4.2 — Connect Encoder to ESP32

Using female-to-female dupont wires:

| Encoder Pin | ESP32 Pin | Notes |
|-------------|-----------|-------|
| Side A, Pin A (left) | GPIO 4 | CLK / rotation channel A |
| Side A, Pin C (middle) | GND | Rotation common — share the GND rail |
| Side A, Pin B (right) | GPIO 5 | DT / rotation channel B |
| Side B, Pin 1 | GND | Button common — share the GND rail |
| Side B, Pin 2 | GPIO 6 | Button signal |

**For the two GND connections:** you can use two separate wires to two different
GND pins on the ESP32, or twist both into one wire going to a single GND pin.

### Step 4.3 — Test

Press the RESET button on the ESP32 (or unplug/replug USB). Then:

1. **Turn the encoder** — the intensity percentage on the OLED should change
2. **Click the encoder** — the mode name should cycle (UTILITY → CANDLE → etc.)
3. **Hold the encoder for 1.5 seconds** — the bottom-left of the OLED should
   toggle between [INT] and [CCT]

**If turning does nothing:** swap the wires on GPIO 4 and GPIO 5.
**If clicking does nothing:** check GPIO 6 connection and that Pin 1 reaches GND.

---

## PHASE 5: Bench Test — Add the LED Strip

### Step 5.1 — Identify Strip Ends

Unroll a short section of the LED strip. Look for:
- The **INPUT** end (your strip has a yellow "INPUT" label)
- Arrows printed on the strip pointing away from the input end
- Three pads/wires: **5V** (red), **GND** (white/black), **DIN** (green/other)

The INPUT end is where you connect. Data flows in the direction of the arrows.

### Step 5.2 — Cut the Strip

**IMPORTANT:** Only cut on the marked cut lines (copper pads between LEDs,
usually every 1 LED or every 3 LEDs, marked with a scissor icon or line).

For the Minuette lamp tray, cut to about 50cm (30 LEDs). But for bench testing,
you can just unroll the whole metre — you'll cut later.

### Step 5.3 — Power Setup

**This is the most important safety step.** The LED strip must be powered
directly from the PSU, NOT through the ESP32.

Assemble the power path:

1. **Mean Well PSU** → barrel jack cable → **barrel jack screw terminal adapter**
2. Loosen the two screws on the adapter. Strip ~8mm from two short pieces of
   wire (from the dupont pack — cut the ends off, or use any spare wire).
   Insert into the screw terminals and tighten.
3. These two wires go into your **WAGO connectors**:

**WAGO #1 — 5V+ bus:**
| Port | Connection |
|------|------------|
| 1 | PSU + wire (from screw terminal) |
| 2 | LED strip 5V (red wire) |
| 3 | ESP32 VIN pin |

**WAGO #2 — GND bus:**
| Port | Connection |
|------|------------|
| 1 | PSU − wire (from screw terminal) |
| 2 | LED strip GND (white wire) |
| 3 | ESP32 GND pin |
| 4 | Encoder commons (both C and Pin 1) |
| 5 | OLED GND |

**To use a WAGO connector:** flip the orange lever up, push the stripped wire in,
flip the lever down. It clicks and locks. To release, flip the lever up again.

### Step 5.4 — Connect LED Data Line

One more dupont wire:

| Strip Pin | ESP32 Pin |
|-----------|-----------|
| DIN (data in) | GPIO 8 |

### Step 5.5 — Move OLED GND to Wago

Now that you have a proper GND bus, move the OLED GND wire from the ESP32's
GND pin to WAGO #2 (the GND bus). The OLED VCC stays on ESP32 3V3.

### Step 5.6 — Unplug USB, Plug In PSU

1. **Unplug the USB cable from the ESP32** — from now on, the ESP32 gets
   its power from the Mean Well PSU via the WAGO 5V+ bus.
2. Plug the IEC (kettle) lead into the Mean Well PSU
3. Plug the Mean Well into the wall

The startup animation should play — a warm sweep across the LEDs, then the
OLED shows the title card, then tries WiFi.

### Step 5.7 — Test Everything

1. **Turn encoder** — LEDs should dim/brighten
2. **Click encoder** — cycle through all six modes. Each should produce
   different light patterns on the strip.
3. **Hold encoder 1.5s** — switch to CCT mode, turn the encoder, the colour
   temperature should shift warm↔cool
4. **Open your phone browser** → go to `http://the-practical.local`
   (or the IP address shown on the OLED)
5. **Move the sliders** on the web UI — the LEDs and OLED should update live

**If the LEDs don't light but the OLED works:**
- Check the WAGO connections — all levers fully clicked down
- Check DIN is on GPIO 8 and you're connected to the INPUT end of the strip
- Check that the PSU barrel jack is properly seated in the adapter

**If everything works on the bench — congratulations.** The electronics are done.
Everything from here is just housing it in the Minuette.

---

## PHASE 6: Count Your LEDs

### Step 6.1 — Measure and Cut

1. Measure the lamp tray in the Minuette
2. Cut the LED strip to fit (on a cut line)
3. **Count the actual LEDs** on your cut piece

### Step 6.2 — Update Config

1. Plug the ESP32 back into USB
2. Open `config.h` in Arduino IDE
3. Change `NUM_LEDS` to your actual count:
   ```cpp
   #define NUM_LEDS    30    // ← your actual number
   ```
4. Upload again

---

## PHASE 7: House It in the Minuette

### Step 7.1 — Prep the Housing

1. Remove the Minuette's back panel (unscrews or unclips)
2. Remove the halogen lamp and reflector
3. Keep the sliding lamp tray and its rails

### Step 7.2 — Mount the LED Strip

1. Peel the adhesive backing off the LED strip
2. Stick it along the lamp tray, centred
3. Route the strip's wires out through the back

### Step 7.3 — Mount the Encoder

1. Drill a **7mm hole** in the back panel where you want the knob
2. Push the encoder through from the inside
3. Slip the washer and nut on from the outside, tighten
4. Press the D-shaft knob onto the shaft

### Step 7.4 — Mount the OLED

Options:
- Cut a rectangular slot in the back panel and hot-glue the OLED behind it
- Mount it inside the housing, visible through the ventilation louvres
- Attach it with sticky tape to the outside (ugly but functional for testing)

### Step 7.5 — Secure the ESP32

Use velcro tape or a cable tie to attach the ESP32 inside the housing.
Make sure the USB-C port is accessible in case you need to reflash.

### Step 7.6 — Reconnect Everything

Reconnect all wires as per Phase 5. Route the PSU barrel jack cable out
through the back of the housing (or through a ventilation slot).

### Step 7.7 — Final Test

1. Plug in the PSU
2. Watch the startup sweep
3. Run through all controls (encoder + web UI)
4. Dial in 2900K — OLED shows "Full CTO — Lee 204"
5. Hand it over

---

## Quick Reference: All Connections

```
ESP32 GPIO 1  ←→  OLED SDA
ESP32 GPIO 2  ←→  OLED SCL
ESP32 GPIO 4  ←→  Encoder Pin A (CLK)
ESP32 GPIO 5  ←→  Encoder Pin B (DT)
ESP32 GPIO 6  ←→  Encoder Pin 2 (SW NO)
ESP32 GPIO 8  ←→  LED Strip DIN
ESP32 VIN     ←→  WAGO 5V+ bus
ESP32 GND     ←→  WAGO GND bus
ESP32 3V3     ←→  OLED VCC

WAGO 5V+: PSU+ | LED 5V | ESP32 VIN
WAGO GND: PSU− | LED GND | ESP32 GND | Encoder C + Pin1 | OLED GND
```

---

## Troubleshooting

| Symptom | Fix |
|---------|-----|
| OLED dark | Check VCC/GND aren't swapped. Check SDA→GPIO1, SCL→GPIO2 |
| Encoder turns, nothing happens | Swap GPIO 4 ↔ GPIO 5 in wiring or config.h |
| Encoder click doesn't work | Check Pin 1 (SW common) reaches GND |
| LEDs don't light | Check WAGO levers are clicked. Check DIN on INPUT end |
| LEDs light but wrong count | Update NUM_LEDS in config.h, re-upload |
| WiFi won't connect | Check SSID/password in config.h (case-sensitive) |
| Can't reach .local address | Use the IP shown on OLED instead |
| USB port not showing | Try different USB-C cable (data cable, not charge-only) |
| Encoder direction reversed | Swap ENC_CLK and ENC_DT values in config.h |

---

*Built with love and ~80 CRI. She deserves better and she knows it.*
