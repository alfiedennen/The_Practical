// ═══════════════════════════════════════════════════════════════
//  THE PRACTICAL — Lean Build
//  A hackable light for a gaffer
// ═══════════════════════════════════════════════════════════════
//
//  Controls:
//    Encoder rotate  → adjust intensity (or CCT in CCT mode)
//    Encoder click   → cycle lighting mode
//    Encoder hold 2s → toggle intensity / CCT adjust
//    Phone browser   → http://the-practical.local (full control)
//
//  Libraries (all via Arduino Library Manager):
//    - NeoPixelBus by Makuna
//    - Adafruit SSD1306  (+ Adafruit GFX)
//    - ArduinoJson by Benoit Blanchon
//
// ═══════════════════════════════════════════════════════════════

#include "config.h"
#include "gels.h"
#include "webui.h"

#include <NeoPixelBus.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Preferences.h>
#include <ArduinoJson.h>
#include <ArduinoOTA.h>

// ─── HARDWARE OBJECTS ───────────────────────────────────────
NeoPixelBus<NeoGrbwFeature, NeoWs2812xMethod> strip(NUM_LEDS, LED_PIN);
Adafruit_SSD1306 oled(128, 64, &Wire, -1);
WebServer server(80);
Preferences prefs;

// ─── STATE ──────────────────────────────────────────────────
enum Mode {
  MODE_UTILITY = 0, MODE_CANDLE, MODE_GOLDEN,
  MODE_SUNRISE, MODE_STORM, MODE_BREATHE, MODE_COUNT
};
const char* MODE_NAMES[] = {
  "UTILITY", "CANDLE", "GOLDEN HR", "SUNRISE", "STORM", "BREATHE"
};

// Core state — all controllable via encoder or web
volatile int  encValue     = DEFAULT_INTENSITY;
uint8_t       intensity    = DEFAULT_INTENSITY;
uint16_t      cct          = DEFAULT_CCT;
int           currentMode  = MODE_UTILITY;  // 0 = manual, 1-5 = built-in effects
uint8_t       effectSpeed  = 128;

// Colour mode: blend between CCT white and RGB hue
uint16_t      hue          = 0;   // 0-360 degrees
uint8_t       sat          = 0;   // 0-255: 0=pure CCT white, 255=pure colour

// Custom effect parameters (used in manual mode / mode 0)
uint8_t       fxFlicker    = 0;   // 0-255: organic candle-like variation
uint8_t       fxStrobe     = 0;   // 0-255: random bright flashes
uint8_t       fxBreathe    = 0;   // 0-255: slow rhythmic pulsing
uint8_t       fxDrift      = 0;   // 0-255: CCT wanders over time

// Encoder sub-state
bool          encAdjustCCT = false;   // false = intensity, true = CCT
volatile unsigned long encLastISR = 0;
unsigned long btnDownAt    = 0;
bool          btnWasDown   = false;
bool          longPressFired = false;

// Power toggle (double-click encoder)
bool          powerOn      = true;
unsigned long lastClickTime = 0;
bool          waitingForDoubleClick = false;

// Timing
unsigned long lastDisplay  = 0;
unsigned long lastLed      = 0;
unsigned long lastChange   = 0;
unsigned long lastWiFiCheck = 0;
bool          dirty        = false;

// ═══════════════════════════════════════════════════════════════
//  COLOUR HELPERS
// ═══════════════════════════════════════════════════════════════

void cctToRGBW(uint16_t kelvin, uint8_t bright,
               uint8_t &r, uint8_t &g, uint8_t &b, uint8_t &w) {
  // Map CCT range to 0.0–1.0
  float t = (float)(constrain(kelvin, CCT_MIN, CCT_MAX) - CCT_MIN)
            / (float)(CCT_MAX - CCT_MIN);

  // White channel peaks around 4500K (SK6812 neutral white)
  float wNorm = (4500.0 - CCT_MIN) / (CCT_MAX - CCT_MIN);
  float wf = 1.0 - 1.6 * fabs(t - wNorm);
  wf = constrain(wf, 0.35, 1.0);

  // RGB correction: red for warmth, blue for cool
  float rf = (1.0 - t) * 0.75;
  float gf = max(0.10 - 0.06 * fabs(t - 0.5), 0.0);
  float bf = t * 0.65;

  // Boost: scale all channels proportionally so the brightest hits 1.0
  // Same colour, much more light
  float peak = max(max(rf, gf), max(bf, wf));
  if (peak > 0.01) {
    float boost = 1.0 / peak;
    rf *= boost;
    gf *= boost;
    bf *= boost;
    wf *= boost;
  }

  // Square-law dimming — feels natural, like tungsten
  float dim = bright / 255.0;
  dim = dim * dim;

  r = (uint8_t)(constrain(rf * dim * 255.0, 0.0, 255.0));
  g = (uint8_t)(constrain(gf * dim * 255.0, 0.0, 255.0));
  b = (uint8_t)(constrain(bf * dim * 255.0, 0.0, 255.0));
  w = (uint8_t)(constrain(wf * dim * 255.0, 0.0, 255.0));
}

void hsvToRgb(float h, float s, float v, float &r, float &g, float &b) {
  int i = (int)(h * 6.0);
  float f = h * 6.0 - i;
  float p = v * (1 - s), q = v * (1 - f * s), t2 = v * (1 - (1 - f) * s);
  switch (i % 6) {
    case 0: r=v;  g=t2; b=p;  break;
    case 1: r=q;  g=v;  b=p;  break;
    case 2: r=p;  g=v;  b=t2; break;
    case 3: r=p;  g=q;  b=v;  break;
    case 4: r=t2; g=p;  b=v;  break;
    case 5: r=v;  g=p;  b=q;  break;
  }
}

// Blend CCT white with RGB hue based on saturation
void getBaseColour(uint16_t kelvin, uint8_t bright,
                   uint8_t &r, uint8_t &g, uint8_t &b, uint8_t &w) {
  cctToRGBW(kelvin, bright, r, g, b, w);
  if (sat == 0) return;

  // Pure colour from hue with same square-law dimming
  float dim = bright / 255.0;
  dim = dim * dim;
  float hr, hg, hb;
  hsvToRgb(hue / 360.0, 1.0, 1.0, hr, hg, hb);
  uint8_t cr = (uint8_t)(constrain(hr * dim * 255.0, 0.0, 255.0));
  uint8_t cg = (uint8_t)(constrain(hg * dim * 255.0, 0.0, 255.0));
  uint8_t cb = (uint8_t)(constrain(hb * dim * 255.0, 0.0, 255.0));

  float blend = sat / 255.0;
  r = (uint8_t)(r * (1.0 - blend) + cr * blend);
  g = (uint8_t)(g * (1.0 - blend) + cg * blend);
  b = (uint8_t)(b * (1.0 - blend) + cb * blend);
  w = (uint8_t)(w * (1.0 - blend));  // white fades out as colour takes over
}

// ═══════════════════════════════════════════════════════════════
//  LED EFFECTS
// ═══════════════════════════════════════════════════════════════

void effectUtility() {
  // If any custom FX params are set, run the custom engine
  if (fxFlicker || fxStrobe || fxBreathe || fxDrift) {
    effectCustom();
    return;
  }
  uint8_t r, g, b, w;
  getBaseColour(cct, intensity, r, g, b, w);
  RgbwColor color(r, g, b, w);
  for (int i = 0; i < NUM_LEDS; i++) strip.SetPixelColor(i, color);
}

void effectCustom() {
  float t = millis() / 1000.0;
  float spd = (effectSpeed / 255.0) * 2.0 + 0.3;

  // Drift: slowly shift CCT over time
  uint16_t k = cct;
  if (fxDrift > 0) {
    float range = (fxDrift / 255.0) * 1500.0;  // up to ±750K
    k = constrain((int)cct + (int)(sin(t * spd * 0.08) * range / 2.0), CCT_MIN, CCT_MAX);
  }

  uint8_t br, bg, bb, bw;
  getBaseColour(k, intensity, br, bg, bb, bw);

  for (int i = 0; i < NUM_LEDS; i++) {
    float mult = 1.0;

    // Flicker: organic candle-like variation per LED
    if (fxFlicker > 0) {
      float str = fxFlicker / 255.0;
      float f = 0.5 + 0.5 * sin(t * spd * 7.3 + i * 0.37);
      float f2 = 0.5 + 0.5 * sin(t * spd * 13.1 + i * 0.83);
      float drop = str * 0.6 * (f * 0.6 + f2 * 0.4);
      mult -= drop;
      // Draft gusts
      float gust = sin(t * spd * 0.31 + i * 0.07);
      if (gust > 0.85) mult -= str * 0.3;
    }

    // Breathe: smooth sinusoidal pulsing
    if (fxBreathe > 0) {
      float str = fxBreathe / 255.0;
      float breath = (sin(t * spd * 1.2 + i * 0.04) + 1.0) / 2.0;
      breath = breath * breath * (3.0 - 2.0 * breath); // smoothstep
      mult -= str * 0.6 * (1.0 - breath);
    }

    // Strobe: random bright flashes
    if (fxStrobe > 0) {
      float str = fxStrobe / 255.0;
      float noise = sin(t * spd * 23.0 + i * 2.7) + sin(t * spd * 37.0 + i * 4.1);
      if (noise > 2.0 - str * 2.0) {
        mult += str * 2.5;
      }
    }

    mult = constrain(mult, 0.05, 3.0);
    strip.SetPixelColor(i, RgbwColor(
      constrain((int)(br * mult), 0, 255),
      constrain((int)(bg * mult), 0, 255),
      constrain((int)(bb * mult), 0, 255),
      constrain((int)(bw * mult), 0, 255)));
  }
}

void effectCandle() {
  float spd = (effectSpeed / 255.0) * 2.0 + 0.3;
  float t = millis() / 1000.0 * spd;
  float dim = (intensity / 255.0);
  dim *= dim;

  for (int i = 0; i < NUM_LEDS; i++) {
    // Three-layer organic flicker
    float flicker = 0.55
      + 0.25 * sin(t * 3.71 + i * 0.37)
      + 0.18 * sin(t * 7.33 + i * 0.83)
      + 0.12 * sin(t * 13.17 + i * 1.23);

    // Occasional draft gusts
    float draft = sin(t * 0.31 + i * 0.07);
    if (draft > 0.82) flicker *= 0.45;
    flicker = constrain(flicker, 0.12, 1.0);

    strip.SetPixelColor(i, RgbwColor(
      (uint8_t)(255 * flicker * dim),
      (uint8_t)(95 * flicker * dim),
      (uint8_t)(8 * flicker * dim),
      (uint8_t)(35 * flicker * dim)));
  }
}

void effectGoldenHour() {
  float t = millis() / 1000.0 * 0.08;
  float dim = (intensity / 255.0); dim *= dim;

  float phase = (sin(t * 0.37) + 1.0) / 2.0;
  uint16_t k = 2200 + (uint16_t)(phase * 1300);

  uint8_t r, g, b, w;
  cctToRGBW(k, 255, r, g, b, w);

  // Pink tint that drifts in and out
  float pink = (sin(t * 0.19 + 1.5) + 1.0) / 2.0;
  r = constrain(r + (uint8_t)(pink * 18), 0, 255);

  for (int i = 0; i < NUM_LEDS; i++) {
    float var = 0.93 + 0.07 * sin(t * 0.53 + i * 0.28);
    strip.SetPixelColor(i, RgbwColor(
      (uint8_t)(r * var * dim), (uint8_t)(g * var * dim),
      (uint8_t)(b * var * dim), (uint8_t)(w * var * dim)));
  }
}

void effectSunrise() {
  float t = millis() / 1000.0 * 0.04;
  float dim = (intensity / 255.0); dim *= dim;

  float phase = (sin(t) + 1.0) / 2.0;
  uint16_t k = 1800 + (uint16_t)(phase * 3800);
  float sunDim = 0.15 + 0.85 * phase;

  uint8_t r, g, b, w;
  cctToRGBW(k, (uint8_t)(sunDim * 255), r, g, b, w);

  // Horizon boost at low phase
  if (phase < 0.2)
    r = constrain(r + (uint8_t)((1.0 - phase / 0.2) * 60), 0, 255);

  RgbwColor color((uint8_t)(r*dim), (uint8_t)(g*dim),
                  (uint8_t)(b*dim), (uint8_t)(w*dim));
  for (int i = 0; i < NUM_LEDS; i++) strip.SetPixelColor(i, color);
}

void effectStorm() {
  static unsigned long nextFlash = 0;
  static int flashCount = 0, flashBright = 0;
  float dim = (intensity / 255.0); dim *= dim;
  unsigned long now = millis();

  if (now > nextFlash && flashCount == 0) flashCount = random(2, 6);
  if (flashCount > 0) {
    flashCount--;
    flashBright = (flashCount % 2 == 0) ? random(150, 255) : random(30, 80);
    if (flashCount == 0) nextFlash = now + random(2000, 8000);
  } else {
    flashBright = max(flashBright - 20, 0);
  }

  for (int i = 0; i < NUM_LEDS; i++) {
    float t = now / 1000.0;
    float turb = 0.7 + 0.3 * sin(t * 0.8 + i * 0.5);
    uint8_t br = (uint8_t)(4*turb*dim), bg = (uint8_t)(6*turb*dim);
    uint8_t bb = (uint8_t)(18*turb*dim), bw = (uint8_t)(2*turb*dim);

    if (flashBright > 10) {
      float fB = (flashBright / 255.0) * (0.7 + 0.3*random(100)/100.0) * dim;
      br = constrain(br + (uint8_t)(180*fB), 0, 255);
      bg = constrain(bg + (uint8_t)(190*fB), 0, 255);
      bb = constrain(bb + (uint8_t)(220*fB), 0, 255);
      bw = constrain(bw + (uint8_t)(255*fB), 0, 255);
    }
    strip.SetPixelColor(i, RgbwColor(br, bg, bb, bw));
  }
}

void effectBreathe() {
  float t = millis() / 1000.0 * 0.4;
  float dim = (intensity / 255.0); dim *= dim;

  for (int i = 0; i < NUM_LEDS; i++) {
    float breath = (sin(t * 1.4 + i * 0.15) + 1.0) / 2.0;
    breath = breath * breath * (3.0 - 2.0 * breath); // smoothstep

    float hue = fmod(t * 0.04 + i * 0.015, 1.0);
    float r, g, b;
    hsvToRgb(hue, 0.55, breath, r, g, b);

    strip.SetPixelColor(i, RgbwColor(
      (uint8_t)(r*255*dim), (uint8_t)(g*255*dim),
      (uint8_t)(b*255*dim), (uint8_t)(breath*35*dim)));
  }
}

void updateLEDs() {
  if (!powerOn) {
    for (int i = 0; i < NUM_LEDS; i++)
      strip.SetPixelColor(i, RgbwColor(0, 0, 0, 0));
    strip.Show();
    return;
  }
  switch (currentMode) {
    case MODE_UTILITY: effectUtility(); break;
    case MODE_CANDLE:  effectCandle();  break;
    case MODE_GOLDEN:  effectGoldenHour(); break;
    case MODE_SUNRISE: effectSunrise(); break;
    case MODE_STORM:   effectStorm();   break;
    case MODE_BREATHE: effectBreathe(); break;
    default:           effectUtility(); break;
  }
  strip.Show();
}

// ═══════════════════════════════════════════════════════════════
//  ENCODER — single knob, dual function
// ═══════════════════════════════════════════════════════════════

void IRAM_ATTR encISR() {
  unsigned long now = millis();
  if (now - encLastISR < ENCODER_DEBOUNCE_MS) return;
  encLastISR = now;

  int dir = (digitalRead(ENC_DT) != digitalRead(ENC_CLK)) ? 1 : -1;
  encValue = constrain(encValue + dir * 5, 0, 255);
}

void handleEncoder() {
  unsigned long now = millis();
  bool pressed = (digitalRead(ENC_SW) == LOW);

  if (pressed && !btnWasDown) {
    // Button just pressed
    btnDownAt = now;
    longPressFired = false;
  }

  if (pressed && !longPressFired && (now - btnDownAt >= LONG_PRESS_MS)) {
    // Long press: toggle CCT/intensity mode
    longPressFired = true;
    encAdjustCCT = !encAdjustCCT;

    // Snap encoder value to current parameter
    noInterrupts();
    encValue = encAdjustCCT
      ? map(cct, CCT_MIN, CCT_MAX, 0, 255)
      : intensity;
    interrupts();
  }

  if (!pressed && btnWasDown) {
    // Button released
    if (!longPressFired && (now - btnDownAt >= 50)) {
      if (waitingForDoubleClick && (now - lastClickTime < 400)) {
        // Double click: toggle power
        waitingForDoubleClick = false;
        powerOn = !powerOn;
        dirty = true; lastChange = now;
      } else {
        // First click — wait for possible second
        waitingForDoubleClick = true;
        lastClickTime = now;
      }
    }
  }

  btnWasDown = pressed;

  // Double-click timeout → execute single click action
  if (waitingForDoubleClick && (now - lastClickTime >= 400)) {
    waitingForDoubleClick = false;
    if (!powerOn) {
      powerOn = true;  // any click when off turns on
    } else {
      currentMode = (currentMode + 1) % MODE_COUNT;
    }
    dirty = true; lastChange = now;
  }

  // Read encoder value and apply to correct parameter
  noInterrupts();
  int ev = encValue;
  interrupts();

  if (encAdjustCCT) {
    uint16_t newCCT = map(ev, 0, 255, CCT_MIN, CCT_MAX);
    // Snap to 25K steps
    newCCT = ((newCCT + 12) / 25) * 25;
    if (newCCT != cct) {
      cct = newCCT; dirty = true; lastChange = now;
      if (!powerOn) powerOn = true;  // encoder turn wakes up
    }
  } else {
    if ((uint8_t)ev != intensity) {
      intensity = (uint8_t)ev;
      dirty = true; lastChange = now;
      if (!powerOn) powerOn = true;  // encoder turn wakes up
    }
  }
}

// ═══════════════════════════════════════════════════════════════
//  OLED DISPLAY
// ═══════════════════════════════════════════════════════════════

void updateDisplay() {
  oled.clearDisplay();
  oled.setTextColor(SSD1306_WHITE);

  if (!powerOn) {
    oled.setTextSize(2);
    oled.setCursor(16, 10);
    oled.print("STANDBY");
    oled.setTextSize(1);
    oled.setCursor(12, 40);
    oled.print("dbl-click to wake");
    if (WiFi.status() == WL_CONNECTED) {
      String ip = WiFi.localIP().toString();
      oled.setCursor(128 - ip.length() * 6, 56);
      oled.print(ip);
    }
    oled.display();
    return;
  }

  // Mode name — big
  oled.setTextSize(2);
  oled.setCursor(0, 0);
  oled.print(MODE_NAMES[currentMode]);

  oled.setTextSize(1);

  if (currentMode == MODE_UTILITY) {
    // CCT + intensity
    oled.setCursor(0, 22);
    oled.printf("%dK", cct);

    int pct = (intensity * 100) / 255;
    oled.setCursor(88, 22);
    oled.printf("%3d%%", pct);

    // Gel equivalent
    const GelEntry& gel = findNearestGel(cct);
    oled.setCursor(0, 34);
    oled.print(gel.name);
    if (String(gel.code) != "\xE2\x80\x94") { // not em-dash
      oled.setCursor(88, 34);
      oled.print(gel.code);
    }

    // Intensity bar
    oled.drawRect(0, 46, 102, 8, SSD1306_WHITE);
    oled.fillRect(1, 47, pct, 6, SSD1306_WHITE);
  } else {
    // Art modes: just intensity
    int pct = (intensity * 100) / 255;
    oled.setCursor(0, 24);
    oled.printf("Intensity: %d%%", pct);

    oled.drawRect(0, 38, 102, 8, SSD1306_WHITE);
    oled.fillRect(1, 39, pct, 6, SSD1306_WHITE);
  }

  // Bottom row: encoder mode indicator + WiFi
  oled.setCursor(0, 56);
  if (encAdjustCCT) {
    oled.print("[CCT]");
  } else {
    oled.print("[INT]");
  }

  if (WiFi.status() == WL_CONNECTED) {
    String ip = WiFi.localIP().toString();
    oled.setCursor(128 - ip.length() * 6, 56);
    oled.print(ip);
  }

  oled.display();
}

// ═══════════════════════════════════════════════════════════════
//  WIFI & WEB SERVER
// ═══════════════════════════════════════════════════════════════

void setupWiFi() {
  WiFi.setHostname(WIFI_HOSTNAME);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  oled.clearDisplay();
  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.print("Connecting WiFi...");
  oled.setCursor(0, 12);
  oled.print(WIFI_SSID);
  oled.display();

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 10000) {
    delay(100);
  }

  if (WiFi.status() == WL_CONNECTED) {
    MDNS.begin(WIFI_HOSTNAME);
    oled.setCursor(0, 28);
    oled.print("Connected!");
    oled.setCursor(0, 40);
    oled.print(WiFi.localIP().toString());
  } else {
    oled.setCursor(0, 28);
    oled.print("Offline — encoder");
    oled.setCursor(0, 40);
    oled.print("still works fine");
  }
  oled.display();
  delay(1200);
}

void sendCORS() {
  server.sendHeader("Access-Control-Allow-Origin", "*");
  server.sendHeader("Access-Control-Allow-Methods", "GET,POST,OPTIONS");
  server.sendHeader("Access-Control-Allow-Headers", "Content-Type");
}

void setupWebServer() {
  // Serve the web UI
  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", WEBUI_HTML);
  });

  // GET current state (polled by web UI)
  server.on("/api/state", HTTP_GET, []() {
    sendCORS();
    const GelEntry& gel = findNearestGel(cct);
    StaticJsonDocument<512> doc;
    doc["intensity"] = intensity;
    doc["cct"]       = cct;
    doc["mode"]      = currentMode;
    doc["speed"]     = effectSpeed;
    doc["power"]     = powerOn;
    doc["gel_name"]  = gel.name;
    doc["gel_code"]  = gel.code;
    doc["flicker"]   = fxFlicker;
    doc["strobe"]    = fxStrobe;
    doc["breathe"]   = fxBreathe;
    doc["drift"]     = fxDrift;
    doc["hue"]       = hue;
    doc["sat"]       = sat;
    String json;
    serializeJson(doc, json);
    server.send(200, "application/json", json);
  });

  // POST new values (from web UI sliders/buttons)
  server.on("/api/set", HTTP_POST, []() {
    sendCORS();
    if (server.hasArg("plain")) {
      StaticJsonDocument<384> doc;
      DeserializationError err = deserializeJson(doc, server.arg("plain"));
      if (err) {
        server.send(400, "application/json", "{\"error\":\"bad JSON\"}");
        return;
      }
      {
        if (doc.containsKey("intensity")) {
          intensity = constrain((int)doc["intensity"], 0, 255);
          noInterrupts();
          if (!encAdjustCCT) encValue = intensity;
          interrupts();
        }
        if (doc.containsKey("cct")) {
          cct = constrain((int)doc["cct"], CCT_MIN, CCT_MAX);
          noInterrupts();
          if (encAdjustCCT) encValue = map(cct, CCT_MIN, CCT_MAX, 0, 255);
          interrupts();
        }
        if (doc.containsKey("mode"))
          currentMode = constrain((int)doc["mode"], 0, MODE_COUNT - 1);
        if (doc.containsKey("speed"))
          effectSpeed = constrain((int)doc["speed"], 0, 255);
        if (doc.containsKey("power"))
          powerOn = (bool)doc["power"];
        if (doc.containsKey("flicker"))
          fxFlicker = constrain((int)doc["flicker"], 0, 255);
        if (doc.containsKey("strobe"))
          fxStrobe = constrain((int)doc["strobe"], 0, 255);
        if (doc.containsKey("breathe"))
          fxBreathe = constrain((int)doc["breathe"], 0, 255);
        if (doc.containsKey("drift"))
          fxDrift = constrain((int)doc["drift"], 0, 255);
        if (doc.containsKey("hue"))
          hue = constrain((int)doc["hue"], 0, 360);
        if (doc.containsKey("sat"))
          sat = constrain((int)doc["sat"], 0, 255);
        dirty = true; lastChange = millis();
      }
    }

    // Return gel info for the UI to display
    const GelEntry& gel = findNearestGel(cct);
    StaticJsonDocument<128> resp;
    resp["ok"]       = true;
    resp["gel_name"] = gel.name;
    resp["gel_code"] = gel.code;
    String json;
    serializeJson(resp, json);
    server.send(200, "application/json", json);
  });

  // Handle CORS preflight (OPTIONS) for any path
  server.onNotFound([]() {
    if (server.method() == HTTP_OPTIONS) {
      sendCORS();
      server.send(204);
    } else {
      server.send(404, "text/plain", "Not found");
    }
  });

  server.begin();
}

// ═══════════════════════════════════════════════════════════════
//  SETTINGS PERSISTENCE
// ═══════════════════════════════════════════════════════════════

void loadSettings() {
  prefs.begin("practical", true);
  int savedInt = prefs.getInt("intensity", DEFAULT_INTENSITY);
  intensity = (uint8_t)savedInt;
  encValue  = savedInt;
  cct         = prefs.getInt("cct", DEFAULT_CCT);
  currentMode = prefs.getInt("mode", MODE_UTILITY);
  effectSpeed = prefs.getInt("speed", 128);
  fxFlicker   = prefs.getInt("flicker", 0);
  fxStrobe    = prefs.getInt("strobe", 0);
  fxBreathe   = prefs.getInt("breathe", 0);
  fxDrift     = prefs.getInt("drift", 0);
  hue         = prefs.getInt("hue", 0);
  sat         = prefs.getInt("sat", 0);
  prefs.end();
}

void saveIfNeeded() {
  if (!dirty) return;
  if (millis() - lastChange < SAVE_DELAY_MS) return;

  prefs.begin("practical", false);
  prefs.putInt("intensity", intensity);
  prefs.putInt("cct", cct);
  prefs.putInt("mode", currentMode);
  prefs.putInt("speed", effectSpeed);
  prefs.putInt("flicker", fxFlicker);
  prefs.putInt("strobe", fxStrobe);
  prefs.putInt("breathe", fxBreathe);
  prefs.putInt("drift", fxDrift);
  prefs.putInt("hue", hue);
  prefs.putInt("sat", sat);
  prefs.end();
  dirty = false;
}

// ═══════════════════════════════════════════════════════════════
//  STARTUP ANIMATION
// ═══════════════════════════════════════════════════════════════

void startupAnimation() {
  // OLED title card
  oled.clearDisplay();
  oled.setTextSize(2);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(16, 10);
  oled.print("THE");
  oled.setCursor(4, 32);
  oled.print("PRACTICAL");
  oled.setTextSize(1);
  oled.setCursor(20, 54);
  oled.print("for a gaffer");
  oled.display();

  // Warm sweep across the LED strip
  for (int i = 0; i < NUM_LEDS; i++) {
    strip.SetPixelColor(i, RgbwColor(180, 60, 5, 80));
    // Fade trailing LEDs
    if (i > 0) {
      for (int j = 0; j < i; j++) {
        RgbwColor c = strip.GetPixelColor(j);
        strip.SetPixelColor(j, RgbwColor(
          (uint8_t)(c.R * 0.9), (uint8_t)(c.G * 0.9),
          (uint8_t)(c.B * 0.9), (uint8_t)(c.W * 0.9)));
      }
    }
    strip.Show();
    delay(18);
  }

  delay(500);

  // Fade out
  for (int step = 0; step < 30; step++) {
    for (int i = 0; i < NUM_LEDS; i++) {
      RgbwColor c = strip.GetPixelColor(i);
      strip.SetPixelColor(i, RgbwColor(
        (uint8_t)(c.R * 0.88), (uint8_t)(c.G * 0.88),
        (uint8_t)(c.B * 0.88), (uint8_t)(c.W * 0.88)));
    }
    strip.Show();
    delay(20);
  }
}

// ═══════════════════════════════════════════════════════════════
//  SETUP
// ═══════════════════════════════════════════════════════════════

void setup() {
  Serial.begin(115200);
  Serial.println("\n=== THE PRACTICAL (lean) ===");

  // OLED
  Wire.begin(OLED_SDA, OLED_SCL);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println("OLED init failed — check wiring (SDA→GPIO1, SCL→GPIO2)");
  }
  oled.clearDisplay();
  oled.display();

  // LEDs
  strip.Begin();
  strip.Show();

  // Random seed (ESP32 has a hardware RNG)
  randomSeed(esp_random());

  startupAnimation();
  loadSettings();

  // Encoder
  pinMode(ENC_CLK, INPUT_PULLUP);
  pinMode(ENC_DT,  INPUT_PULLUP);
  pinMode(ENC_SW,  INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(ENC_CLK), encISR, FALLING);

  // WiFi (non-blocking — works fine without)
  setupWiFi();
  setupWebServer();

  // OTA updates over WiFi
  if (WiFi.status() == WL_CONNECTED) {
    ArduinoOTA.setHostname(WIFI_HOSTNAME);
    ArduinoOTA.begin();
  }

  Serial.println("Ready.");
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("http://%s.local\n", WIFI_HOSTNAME);
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  }
}

// ═══════════════════════════════════════════════════════════════
//  LOOP
// ═══════════════════════════════════════════════════════════════

void loop() {
  unsigned long now = millis();

  handleEncoder();

  if (now - lastLed >= LED_UPDATE_MS) {
    lastLed = now;
    updateLEDs();
  }

  if (now - lastDisplay >= DISPLAY_UPDATE_MS) {
    lastDisplay = now;
    updateDisplay();
  }

  server.handleClient();
  ArduinoOTA.handle();
  saveIfNeeded();

  // WiFi auto-reconnect every 10 seconds
  if (now - lastWiFiCheck >= 10000) {
    lastWiFiCheck = now;
    if (WiFi.status() != WL_CONNECTED) {
      WiFi.disconnect();
      WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    }
  }
}
