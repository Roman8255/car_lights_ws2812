// ================================================================
//  CarLights – ESP32 interiérové/exteriérové LED osvetlenie auta
// ================================================================
//  Potrebné knižnice (Arduino Library Manager):
//    - Adafruit NeoPixel
//  Vstavaný v ESP32 core:
//    - WiFi, WebServer, ESPmDNS, Preferences
// ================================================================
//  Po nahratí sa ESP32 vytvorí WiFi AP:
//    SSID: CarLights   Heslo: carlights123
//    Adresa: http://192.168.4.1  alebo  http://carlights.local
// ================================================================

#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <Adafruit_NeoPixel.h>
#include <Preferences.h>
#include <math.h>

#include "config.h"
#include "effects.h"
#include "webui.h"

// ==================== HARDWARE ====================
Adafruit_NeoPixel strip_dash(NUM_LEDS_DASH,  DATA_PIN_DASH,  NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel strip_under(NUM_LEDS_UNDER, DATA_PIN_UNDER, NEO_GRB + NEO_KHZ800);

// ==================== NETWORK ====================
WebServer server(80);

// ==================== PERSISTENCE ====================
Preferences prefs;
bool     settingsDirty   = false;
uint32_t settingsDirtyMs = 0;
const uint32_t SAVE_DELAY_MS = 2000;   // oneskorenie ukladania – šetrí flash

// ==================== STATE ====================
LightSettings settings;

Profile profiles[MAX_PROFILES];
int     profileCount = 0;

bool interiorLightDetected = false;
// Crossfade pre dashboard (AUTO): uchovávame jas pred a po
bool    dashFadeActive   = false;
uint8_t dashFadeFromBri  = 0;
uint8_t dashFadeToBri    = 0;

// Posledný skutočne zobrazený jas (pre plynulé vypnutie bez skoku)
uint8_t dashActiveBri  = 0;
uint8_t underActiveBri = 0;

bool locked_car = false;
volatile uint32_t lockPulseCount = 0;  // inkrementované v ISR
bool prevLockedCar = false;
uint32_t lastLockPulseMs = 0;          // čas posledného impulzu z LOCK_DIODE_INPUT_PIN
const uint32_t LOCK_PULSE_TIMEOUT_MS = 4200;  // bez impulzu 4.2 s = odomknuté (>2× interval 2s)

// ==================== LOCK FSM ====================
enum LockFsmState {
  LOCK_FSM_IDLE,            // normálna prevádzka
  LOCK_FSM_WAIT_RELAY_OFF,  // zamknuté: strip → OFF, čakáme 2s → relay LOW
  LOCK_FSM_LOCKED,          // plne zamknuté (relay LOW)
  LOCK_FSM_WAIT_RESTORE,    // odomknuté: relay HIGH, čakáme 2s → obnov dashMode
};

LockFsmState lockFsmState   = LOCK_FSM_IDLE;
uint32_t     lockFsmTimerMs = 0;
int          savedDashMode  = DASH_OFF;

// Cieľový stav pásov
bool dashShouldBeOn  = false;
bool underShouldBeOn = false;

// Predchádzajúci stav (detekcia zmien)
bool prevDashOn  = false;
bool prevUnderOn = false;

// Animácia
AnimState dashAnim  = { false, false, 0, 0.0f };
AnimState underAnim = { false, false, 0, 0.0f };

// Debounce senzora
uint32_t interiorDebounceMs = 0;
const uint32_t INTERIOR_DEBOUNCE_MS = 150;

// ==================== BUTTON (CONSOLE) ====================
// GPIO34 nemá interné pull-up/down. Predpokladá sa externé zapojenie.
const bool     BUTTON_ACTIVE_LOW   = false;    // true: stlačené = LOW
const uint32_t BUTTON_DEBOUNCE_MS  = 50;
const uint32_t BUTTON_HOLD_MS      = 1000;    // 1 s držanie = prepínanie profilov

bool     btnPrevState    = false;  // posledný stabilný stav
uint32_t btnChangeMs     = 0;
uint32_t btnPressStartMs = 0;
bool     btnHoldFired    = false;

int currentProfileIndex  = 0;      // dlhé podržanie cykluje profily

// ==================== PERSISTENCE HELPERS ====================

void saveSettings() {
  prefs.putBytes("cfg", &settings, sizeof(LightSettings));
  settingsDirty = false;
  Serial.println("[NVS] Settings saved");
}

void loadSettings() {
  if (prefs.getBytes("cfg", &settings, sizeof(LightSettings)) != sizeof(LightSettings)) {
    settings = DEFAULT_SETTINGS;
    Serial.println("[NVS] Using default settings");
  }
}

void markDirty() {
  settingsDirty   = true;
  settingsDirtyMs = millis();
}

void saveProfiles() {
  prefs.putInt("pCnt", profileCount);
  for (int i = 0; i < profileCount; i++) {
    char key[10];
    snprintf(key, sizeof(key), "p%d", i);
    prefs.putBytes(key, &profiles[i], sizeof(Profile));
  }
  Serial.printf("[NVS] Saved %d profiles\n", profileCount);
}

void loadProfiles() {
  profileCount = prefs.getInt("pCnt", 0);
  if (profileCount > MAX_PROFILES) profileCount = 0;
  for (int i = 0; i < profileCount; i++) {
    char key[10];
    snprintf(key, sizeof(key), "p%d", i);
    if (prefs.getBytes(key, &profiles[i], sizeof(Profile)) != sizeof(Profile)) {
      profiles[i].used = false;
    }
  }
  Serial.printf("[NVS] Loaded %d profiles\n", profileCount);
}

// ==================== INTERIOR LIGHT SENSOR ====================

// Forward declaration for animation helper used below
void startAnimation(AnimState& a, bool turningOn);

// ISR pre lock diódu – aktívna LOW (pull-up, impulz ide ku zemi).
// Reaguje na obe hrany (CHANGE): meria šírku LOW impulzu a počíta len
// tie, ktoré sú dlhšie ako LOCK_MIN_PULSE_MS – krátke hroty = šum.
// Medzi dvoma počítanými impulzmi musí uplynúť LOCK_ISR_DEBOUNCE_MS.
static volatile uint32_t isrPulseStartMs = 0;

void IRAM_ATTR lockDiodeISR() {
  static uint32_t lastCountedMs = 0;
  uint32_t now = millis();

  if (digitalRead(LOCK_DIODE_INPUT_PIN) == LOW) {
    // Začiatok impulzu – signál klesol ku zemi
    isrPulseStartMs = now;
  } else {
    // Koniec impulzu – signál sa vrátil na HIGH; over šírku a debounce
    if (isrPulseStartMs > 0) {
      uint32_t width = now - isrPulseStartMs;
      isrPulseStartMs = 0;
      if (width >= LOCK_MIN_PULSE_MS && now - lastCountedMs >= LOCK_ISR_DEBOUNCE_MS) {
        lockPulseCount++;
        lastCountedMs = now;
      }
    }
  }
}

void readInteriorLight() {
  int raw = analogRead(INTERIOR_LIGHT_PIN);
  // Invertovaný vstup: vysoká úroveň = OFF, nízka = ON
  bool detected = (raw <= INTERIOR_THRESHOLD);

  if (detected != interiorLightDetected) {
    if (millis() - interiorDebounceMs > INTERIOR_DEBOUNCE_MS) {
      interiorLightDetected = detected;
      interiorDebounceMs = millis();
      Serial.printf("[SENSOR] Interior light: %s (ADC=%d)\n",
                    detected ? "ON" : "OFF", raw);

      // V AUTO režime pre dashboard spusti plynulý prechod medzi jasmi
      if (settings.dashMode == DASH_AUTO) {
        bool prevDetected = !detected;
        uint8_t prevBri = (prevDetected ? settings.interiorBrightness
                                        : settings.ambientBrightness);
        uint8_t nextBri = (detected ? settings.interiorBrightness
                                    : settings.ambientBrightness);
        dashFadeFromBri = prevBri;
        dashFadeToBri   = nextBri;
        dashFadeActive  = true;
        startAnimation(dashAnim, nextBri > prevBri);
      }
    }
  } else {
    interiorDebounceMs = millis();
  }
}

// ==================== BUTTON HANDLER ====================
void handleButton() {
  bool rawPressed = (digitalRead(CONSOLE_BUTTON_PIN) == (BUTTON_ACTIVE_LOW ? LOW : HIGH));
  uint32_t now = millis();

  // Debounce hraníc
  if (rawPressed != btnPrevState) {
    if (now - btnChangeMs > BUTTON_DEBOUNCE_MS) {
      // Stav sa stabilne zmenil
      btnPrevState = rawPressed;
      btnChangeMs = now;
      if (rawPressed) {
        // Stlačené
        btnPressStartMs = now;
        btnHoldFired = false;
      } else {
        // Pustené
        if (!btnHoldFired) {
          // Krátky klik → cykluj DASH mód (OFF → ON → AUTO → OFF)
          settings.dashMode = (settings.dashMode + 1) % 3;  // 0..2
          markDirty();
          Serial.printf("[BTN] Short press → dashMode=%d\n", settings.dashMode);
        }
      }
    }
  } else if (rawPressed) {
    // Držanie tlačidla
    if (!btnHoldFired && (now - btnPressStartMs >= BUTTON_HOLD_MS)) {
      btnHoldFired = true;
      if (profileCount > 0) {
        currentProfileIndex++;
        if (currentProfileIndex >= profileCount) currentProfileIndex = 0;
        settings = profiles[currentProfileIndex].settings;
        markDirty();
        startAnimation(dashAnim, true);
        startAnimation(underAnim, true);
        Serial.printf("[BTN] Long press → profile %d ('%s')\n", currentProfileIndex, profiles[currentProfileIndex].name);
      } else {
        Serial.println("[BTN] Long press but no profiles available");
      }
    }
  }
}

// ==================== STRIP STATE MANAGEMENT ====================

void startAnimation(AnimState& a, bool turningOn) {
  a.active    = true;
  a.turningOn = turningOn;
  a.startTime = millis();
  a.progress  = 0.0f;
}

void updateStripTargets() {
  // Dashboard
  switch (settings.dashMode) {
    case DASH_OFF:  dashShouldBeOn = false; break;
    case DASH_ON:   dashShouldBeOn = true;  break;
    case DASH_AUTO: dashShouldBeOn = true;  break;  // AUTO: vždy zapnuté; jas podľa senzora
  }

  // Under
  underShouldBeOn = (settings.underOn != 0);

  // Detekcia zmien → spustenie animácie
  if (dashShouldBeOn != prevDashOn) {
    startAnimation(dashAnim, dashShouldBeOn);
    prevDashOn = dashShouldBeOn;
  }
  if (underShouldBeOn != prevUnderOn) {
    startAnimation(underAnim, underShouldBeOn);
    prevUnderOn = underShouldBeOn;
  }
}

void updateAnimation(AnimState& a) {
  if (!a.active) return;

  uint16_t dur = settings.transitionDuration;
  if (settings.transitionEffect == EFF_INSTANT) dur = 1;

  uint32_t elapsed = millis() - a.startTime;
  a.progress = (float)elapsed / (float)dur;

  if (a.progress >= 1.0f) {
    a.progress = 1.0f;
    a.active   = false;
  }
}

// ==================== LED UPDATE ====================

void updateStrip(Adafruit_NeoPixel& strip, int numLeds, int centerIdx,
                 AnimState& anim, bool shouldBeOn, uint8_t brightness,
                 bool mirroredCenter = false) {

  if (anim.active) {
    // Prebieha animácia; pri crossfade používame vždy dopredný čas (p=progress)
    bool isDashFade = (&strip == &strip_dash && dashFadeActive);
    float p = isDashFade ? anim.progress
                         : (anim.turningOn ? anim.progress : (1.0f - anim.progress));
    uint32_t color = getTargetColor(settings, brightness);
    if (isDashFade) {
      uint32_t base = getTargetColor(settings, dashFadeFromBri);
      TransitionEffect eff = (TransitionEffect)settings.transitionEffect;
      bool invertSpatial = false;
      if (!anim.turningOn) {
        if (eff == EFF_FROM_CENTER)      eff = EFF_FROM_EDGES;
        else if (eff == EFF_FROM_EDGES) eff = EFF_FROM_CENTER;
        else if (eff == EFF_WAVE)       invertSpatial = true;
      }
      applyTransition(strip, numLeds, centerIdx, color, p,
                      eff, base, invertSpatial, mirroredCenter);
    } else {
      // Pri vypínaní začneme z posledného skutočne zobrazeného jasu (nie z nového dashBri)
      uint32_t fromColor = anim.turningOn ? color
        : getTargetColor(settings, (&strip == &strip_dash) ? dashActiveBri : underActiveBri);
      applyTransition(strip, numLeds, centerIdx, fromColor, p,
                      (TransitionEffect)settings.transitionEffect, 0, false,
                      mirroredCenter);
    }

  } else if (shouldBeOn) {
    // Pás je zapnutý – buď statická farba alebo continuous efekt
    uint32_t color = getTargetColor(settings, brightness);
    uint32_t now   = millis();

    switch (settings.continuousEffect) {
      case CONT_BREATHING:
        applyBreathing(strip, numLeds, color, now, settings.continuousSpeed);
        break;
      case CONT_RAINBOW:
        applyRainbow(strip, numLeds, brightness, now, mirroredCenter, centerIdx,
                     settings.continuousSpeed, settings.rainbowHueRange);
        break;
      case CONT_SOLID_HUE:
        applySolidHue(strip, numLeds, brightness, now, settings.continuousSpeed);
        break;
      default:
        for (int i = 0; i < numLeds; i++) strip.setPixelColor(i, color);
        break;
    }

  } else {
    // Vypnutý
    for (int i = 0; i < numLeds; i++) strip.setPixelColor(i, 0);
  }

  strip.show();
}

void updateLEDs() {
  // Jas pre dash závisí od režimu
  uint8_t dashBri = settings.ambientBrightness;
  if (settings.dashMode == DASH_ON) {
    // V režime ON svieti stále jasom Interior Light
    dashBri = settings.interiorBrightness;
  } else if (settings.dashMode == DASH_AUTO && interiorLightDetected) {
    // V AUTO pri rozsvietení interiéru prepnúť na Interior Light jas
    dashBri = settings.interiorBrightness;
  }
  uint8_t underBri = settings.ambientBrightness;

  updateAnimation(dashAnim);
  updateAnimation(underAnim);

  if (!dashAnim.active) {
    dashFadeActive = false;
  }

  // Ulož aktuálny jas kým sú pásy zapnuté – použije sa pri vypínaní
  if (dashShouldBeOn)  dashActiveBri  = dashBri;
  if (underShouldBeOn) underActiveBri = underBri;

  updateStrip(strip_dash,  NUM_LEDS_DASH,  DASH_CENTER,
              dashAnim,  dashShouldBeOn,  dashBri,  true);   // mirroredCenter: 69→0 | 70→139
  updateStrip(strip_under, NUM_LEDS_UNDER, UNDER_CENTER,
              underAnim, underShouldBeOn, underBri);
}

// ==================== JSON HELPERS ====================

String settingsToJson() {
  String j = "{";
  j += "\"dashMode\":"    + String(settings.dashMode)           + ",";
  j += "\"underOn\":"     + String(settings.underOn)            + ",";
  j += "\"ambientBri\":"  + String(settings.ambientBrightness)  + ",";
  j += "\"interiorBri\":" + String(settings.interiorBrightness) + ",";
  j += "\"colorR\":"      + String(settings.colorR)             + ",";
  j += "\"colorG\":"      + String(settings.colorG)             + ",";
  j += "\"colorB\":"      + String(settings.colorB)             + ",";
  j += "\"cctMode\":"     + String(settings.cctMode)            + ",";
  j += "\"cctK\":"        + String(settings.cctKelvin)          + ",";
  j += "\"effect\":"      + String(settings.transitionEffect)   + ",";
  j += "\"duration\":"    + String(settings.transitionDuration) + ",";
  j += "\"contEffect\":"  + String(settings.continuousEffect)   + ",";
  j += "\"contSpeed\":"   + String(settings.continuousSpeed)     + ",";
  j += "\"rainbowRange\":" + String(settings.rainbowHueRange)     + ",";
  j += "\"interiorLight\":" + String(interiorLightDetected ? 1 : 0) + ",";
  j += "\"lockedCar\":"    + String(locked_car             ? 1 : 0) + ",";
  j += "\"dashOn\":"      + String(dashShouldBeOn ? 1 : 0)     + ",";
  j += "\"underOnNow\":"  + String(underShouldBeOn ? 1 : 0);
  j += "}";
  return j;
}

String profilesToJson() {
  String j = "[";
  for (int i = 0; i < profileCount; i++) {
    if (i > 0) j += ",";
    j += "{\"name\":\"" + String(profiles[i].name) + "\",\"idx\":" + String(i) + "}";
  }
  j += "]";
  return j;
}

// ==================== DEBUG JSON ====================

String debugToJson() {
  uint32_t now = millis();
  String j = "{";

  // System
  j += "\"uptime\":"      + String(now)                              + ",";
  j += "\"cpuMhz\":"      + String(getCpuFrequencyMhz())             + ",";
  j += "\"freeHeap\":"    + String(ESP.getFreeHeap())                + ",";
  j += "\"wifiClients\":" + String(WiFi.softAPgetStationNum())       + ",";

  // Lock
  j += "\"lockedCar\":"        + String(locked_car ? 1 : 0)         + ",";
  j += "\"lockFsmState\":"     + String((int)lockFsmState)           + ",";
  j += "\"msSinceLastPulse\":" + String(lastLockPulseMs > 0
                                          ? (int32_t)(now - lastLockPulseMs)
                                          : -1)                      + ",";

  // Sensor
  j += "\"interiorLight\":" + String(interiorLightDetected ? 1 : 0) + ",";

  // GPIO pins (analogRead len na ADC vstupoch, lock diode iba digitalRead)
  j += "\"pin32adc\":" + String(analogRead(INTERIOR_LIGHT_PIN))      + ",";
  j += "\"pin33adc\":" + String(analogRead(INTERIOR_BACK_LIGHT_PIN)) + ",";
  j += "\"pin34dig\":" + String(digitalRead(CONSOLE_BUTTON_PIN))     + ",";
  j += "\"pin35dig\":" + String(digitalRead(LOCK_DIODE_INPUT_PIN))   + ",";
  j += "\"relayOut\":" + String(digitalRead(LED_CONVERTER_RELAY_PIN))+ ",";

  // LED strips
  j += "\"dashShouldBeOn\":"    + String(dashShouldBeOn  ? 1 : 0)   + ",";
  j += "\"underShouldBeOn\":"   + String(underShouldBeOn ? 1 : 0)   + ",";
  j += "\"dashActiveBri\":"     + String(dashActiveBri)              + ",";
  j += "\"underActiveBri\":"    + String(underActiveBri)             + ",";
  j += "\"dashAnimActive\":"    + String(dashAnim.active  ? 1 : 0)  + ",";
  j += "\"dashAnimProgress\":"  + String(dashAnim.progress,  3)     + ",";
  j += "\"dashFadeActive\":"    + String(dashFadeActive    ? 1 : 0) + ",";
  j += "\"underAnimActive\":"   + String(underAnim.active  ? 1 : 0) + ",";
  j += "\"underAnimProgress\":" + String(underAnim.progress, 3)     + ",";

  // Settings
  j += "\"dashMode\":"      + String(settings.dashMode)             + ",";
  j += "\"underOn\":"       + String(settings.underOn)              + ",";
  j += "\"contEffect\":"    + String(settings.continuousEffect)     + ",";
  j += "\"settingsDirty\":" + String(settingsDirty ? 1 : 0);

  j += "}";
  return j;
}

// ==================== WEB SERVER HANDLERS ====================

void handleRoot() {
  server.send(200, "text/html", HTML_PAGE);
}

void handleDebugPage() {
  server.send(200, "text/html", HTML_DEBUG);
}

void handleDebugApi() {
  server.send(200, "application/json", debugToJson());
}

void handleStatus() {
  String json = "{\"settings\":" + settingsToJson() + ",\"profiles\":" + profilesToJson() + "}";
  server.send(200, "application/json", json);
}

void handleSet() {
  if (server.hasArg("dashMode"))    settings.dashMode            = server.arg("dashMode").toInt();
  if (server.hasArg("underOn"))     settings.underOn             = server.arg("underOn").toInt();
  if (server.hasArg("ambientBri"))  settings.ambientBrightness   = server.arg("ambientBri").toInt();
  if (server.hasArg("interiorBri")) settings.interiorBrightness  = server.arg("interiorBri").toInt();
  if (server.hasArg("colorR"))      settings.colorR              = server.arg("colorR").toInt();
  if (server.hasArg("colorG"))      settings.colorG              = server.arg("colorG").toInt();
  if (server.hasArg("colorB"))      settings.colorB              = server.arg("colorB").toInt();
  if (server.hasArg("cctMode"))     settings.cctMode             = server.arg("cctMode").toInt();
  if (server.hasArg("cctK"))        settings.cctKelvin           = server.arg("cctK").toInt();
  if (server.hasArg("effect"))      settings.transitionEffect    = server.arg("effect").toInt();
  if (server.hasArg("duration"))    settings.transitionDuration  = server.arg("duration").toInt();
  if (server.hasArg("contEffect"))    settings.continuousEffect  = server.arg("contEffect").toInt();
  if (server.hasArg("contSpeed"))     settings.continuousSpeed   = constrain(server.arg("contSpeed").toInt(), 1, 10);
  if (server.hasArg("rainbowRange"))  settings.rainbowHueRange   = constrain(server.arg("rainbowRange").toInt(), 5, 100);

  markDirty();
  server.send(200, "application/json", settingsToJson());
}

void handlePreview() {
  // Reštart animácie pre ukážku efektu
  if (dashShouldBeOn  || settings.dashMode  != DASH_OFF) startAnimation(dashAnim,  true);
  if (underShouldBeOn || settings.underOn)               startAnimation(underAnim, true);
  // Dočasne zapni oba pásy pre preview
  dashShouldBeOn  = true;  prevDashOn  = true;
  underShouldBeOn = true;  prevUnderOn = true;
  server.send(200, "application/json", "{\"ok\":1}");
}

// ----- PROFILE ENDPOINTS -----

void handleProfileSave() {
  if (!server.hasArg("name")) {
    server.send(400, "application/json", "{\"error\":\"Missing name\"}");
    return;
  }
  String name = server.arg("name");
  name.trim();
  if (name.length() == 0 || name.length() >= PROFILE_NAME_MAX) {
    server.send(400, "application/json", "{\"error\":\"Invalid name\"}");
    return;
  }

  // Najdi existujúci alebo vytvor nový
  int idx = -1;
  for (int i = 0; i < profileCount; i++) {
    if (String(profiles[i].name) == name) { idx = i; break; }
  }
  if (idx < 0) {
    if (profileCount >= MAX_PROFILES) {
      server.send(400, "application/json", "{\"error\":\"Max profiles reached (8)\"}");
      return;
    }
    idx = profileCount++;
  }

  strncpy(profiles[idx].name, name.c_str(), PROFILE_NAME_MAX - 1);
  profiles[idx].name[PROFILE_NAME_MAX - 1] = '\0';
  profiles[idx].settings = settings;
  profiles[idx].used     = true;

  saveProfiles();
  server.send(200, "application/json", profilesToJson());
  Serial.printf("[PROFILE] Saved '%s' at slot %d\n", profiles[idx].name, idx);
}

void handleProfileLoad() {
  if (!server.hasArg("name")) {
    server.send(400, "application/json", "{\"error\":\"Missing name\"}");
    return;
  }
  String name = server.arg("name");

  for (int i = 0; i < profileCount; i++) {
    if (String(profiles[i].name) == name) {
      settings = profiles[i].settings;
      markDirty();
      server.send(200, "application/json", settingsToJson());
      Serial.printf("[PROFILE] Loaded '%s'\n", profiles[i].name);
      return;
    }
  }

  server.send(404, "application/json", "{\"error\":\"Not found\"}");
}

void handleProfileDelete() {
  if (!server.hasArg("name")) {
    server.send(400, "application/json", "{\"error\":\"Missing name\"}");
    return;
  }
  String name = server.arg("name");

  for (int i = 0; i < profileCount; i++) {
    if (String(profiles[i].name) == name) {
      // Posuň zvyšné profily
      for (int j = i; j < profileCount - 1; j++) {
        profiles[j] = profiles[j + 1];
      }
      profileCount--;
      saveProfiles();
      server.send(200, "application/json", profilesToJson());
      Serial.printf("[PROFILE] Deleted '%s'\n", name.c_str());
      return;
    }
  }

  server.send(404, "application/json", "{\"error\":\"Not found\"}");
}

// ==================== WEB SERVER SETUP ====================

void setupWebServer() {
  server.on("/",                handleRoot);
  server.on("/debug",           handleDebugPage);
  server.on("/api/status",      handleStatus);
  server.on("/api/set",         handleSet);
  server.on("/api/preview",     handlePreview);
  server.on("/api/debug",       handleDebugApi);
  server.on("/api/profile/save",   handleProfileSave);
  server.on("/api/profile/load",   handleProfileLoad);
  server.on("/api/profile/delete", handleProfileDelete);
  server.begin();
}

// ==================== SETUP ====================

void setup() {
  Serial.begin(115200);
  delay(200);
  Serial.println("\n============================");
  Serial.println("   CarLights v1.0  ESP32");
  Serial.println("============================");

  // Senzor interiérového svetla
  pinMode(INTERIOR_LIGHT_PIN, INPUT);
  pinMode(INTERIOR_BACK_LIGHT_PIN, INPUT);
  pinMode(CONSOLE_BUTTON_PIN, INPUT);
  pinMode(LED_CONVERTER_RELAY_PIN, OUTPUT);
  digitalWrite(LED_CONVERTER_RELAY_PIN, HIGH);  // relé zapnuté hneď po štarte
  pinMode(LOCK_DIODE_INPUT_PIN, INPUT);

  // Prerušovanie na obe hrany – ISR meria šírku LOW impulzu (aktívna LOW)
  attachInterrupt(digitalPinToInterrupt(LOCK_DIODE_INPUT_PIN), lockDiodeISR, CHANGE);

  // NVS – načítaj uložené nastavenia a profily
  prefs.begin("carlights", false);
  loadSettings();
  loadProfiles();

  // LED pásy
  strip_dash.begin();
  strip_under.begin();
  strip_dash.show();   // všetko zhasnuté
  strip_under.show();

  // Počiatočný stav
  prevDashOn       = false;
  prevUnderOn      = false;
  dashShouldBeOn   = false;
  underShouldBeOn  = false;

  // WiFi Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, 0, AP_MAX_CONN);
  delay(100);
  Serial.print("WiFi AP: ");
  Serial.println(AP_SSID);
  Serial.print("IP:      ");
  Serial.println(WiFi.softAPIP());

  // mDNS → http://carlights.local
  if (MDNS.begin("carlights")) {
    Serial.println("mDNS:    http://carlights.local");
    MDNS.addService("http", "tcp", 80);
  }

  // Web server
  setupWebServer();
  Serial.println("Web server started on port 80");
  Serial.println("============================\n");
}

// ==================== LOCK STATE MACHINE ====================

void handleLockState() {
  bool lockedChanged = (locked_car != prevLockedCar);
  prevLockedCar = locked_car;

  switch (lockFsmState) {

    case LOCK_FSM_IDLE:
      if (lockedChanged && locked_car) {
        // Auto práve zamknuté: ulož dashMode, vypni strip, spusti časovač
        savedDashMode     = settings.dashMode;
        settings.dashMode = DASH_OFF;
        markDirty();
        lockFsmTimerMs    = millis();
        lockFsmState      = LOCK_FSM_WAIT_RELAY_OFF;
        Serial.printf("[LOCK] Zamknuté – savedDashMode=%d, strip→OFF, relay LOW za %dms\n", savedDashMode, LOCK_RELAY_DELAY_MS);
      }
      break;

    case LOCK_FSM_WAIT_RELAY_OFF:
      if (millis() - lockFsmTimerMs >= LOCK_RELAY_DELAY_MS) {
        digitalWrite(LED_CONVERTER_RELAY_PIN, LOW);
        server.stop();
        MDNS.end();
        WiFi.mode(WIFI_OFF);          // vypni WiFi rádio
        setCpuFrequencyMhz(80);       // zníž CPU: 240 → 80 MHz
        lockFsmState = LOCK_FSM_LOCKED;
        Serial.println("[LOCK] Relay OFF | WiFi OFF | CPU 80 MHz");
      }
      // Ak by sa medzitým odomklo, resetuj
      if (lockedChanged && !locked_car) {
        settings.dashMode = savedDashMode;
        markDirty();
        lockFsmState = LOCK_FSM_IDLE;
        Serial.println("[LOCK] Odomknuté skôr ako relay LOW – obnovujem");
      }
      break;

    case LOCK_FSM_LOCKED:
      if (lockedChanged && !locked_car) {
        // Odomknuté: obnov CPU, zapni relay, reštartuj WiFi AP + web server
        setCpuFrequencyMhz(240);      // obnov CPU: 80 → 240 MHz
        digitalWrite(LED_CONVERTER_RELAY_PIN, HIGH);
        WiFi.mode(WIFI_AP);
        WiFi.softAP(AP_SSID, AP_PASSWORD, AP_CHANNEL, 0, AP_MAX_CONN);
        delay(100);
        if (MDNS.begin("carlights")) {
          MDNS.addService("http", "tcp", 80);
        }
        setupWebServer();
        lockFsmTimerMs = millis();
        lockFsmState   = LOCK_FSM_WAIT_RESTORE;
        Serial.printf("[LOCK] Odomknuté – CPU 240 MHz | relay HIGH | WiFi AP ON | strip obnov za %dms\n", LOCK_RELAY_DELAY_MS);
      }
      break;

    case LOCK_FSM_WAIT_RESTORE:
      if (millis() - lockFsmTimerMs >= LOCK_RELAY_DELAY_MS) {
        settings.dashMode = savedDashMode;
        markDirty();
        lockFsmState = LOCK_FSM_IDLE;
        Serial.printf("[LOCK] Strip obnovený – dashMode=%d\n", savedDashMode);
      }
      break;
  }
}

// ==================== LOOP ====================

void main_loop() {
  uint32_t now = millis();

  // Odčítaj a okamžite resetuj ISR počítadlo (každý cyklus ~5 ms)
  noInterrupts();
  uint32_t pulses = lockPulseCount;
  lockPulseCount  = 0;
  interrupts();
  if (pulses > 0) lastLockPulseMs = now;

  // Zamknuté = impulz videný za posledných LOCK_PULSE_TIMEOUT_MS (5 s > 2× interval 2s)
  // lastLockPulseMs == 0 → žiadny impulz od štartu → odomknuté
  locked_car = (lastLockPulseMs > 0) && (now - lastLockPulseMs < LOCK_PULSE_TIMEOUT_MS);

  handleLockState();      // 0. Lock/Unlock FSM

  // Keď je auto zamknuté: WiFi aj relay sú vypnuté – len čakáme na impulz
  if (lockFsmState == LOCK_FSM_LOCKED) {
    delay(50);  // 20 Hz stačí, šetrí energiu
    return;
  }

  server.handleClient();  // 1. Web server
  readInteriorLight();    // 2. Senzor interiérového svetla
  handleButton();         // 2b. Tlačidlo – krátky/ dlhy stisk
  updateStripTargets();   // 3. Aktualizuj cieľové stavy pásov
  updateLEDs();           // 4. Aktualizuj LED pásy (animácia + efekty)

  // 5. Oneskorené ukladanie nastavení do NVS
  if (settingsDirty && (millis() - settingsDirtyMs > SAVE_DELAY_MS)) {
    saveSettings();
  }

  // ~200 Hz update rate
  delay(5);
}


void test_loop() {
  uint32_t now = millis();

  noInterrupts();
  uint32_t pulses = lockPulseCount;
  lockPulseCount  = 0;
  interrupts();
  if (pulses > 0) lastLockPulseMs = now;

  locked_car = (lastLockPulseMs > 0) && (now - lastLockPulseMs < LOCK_PULSE_TIMEOUT_MS);

  // Každé 2 sekundy vypíš debug info
  static uint32_t debugMs = 0;
  if (now - debugMs >= 2000) {
    debugMs = now;
    Serial.printf("[LOCK] pulses=%u locked_car=%d lastPulse=%ums ago raw=%d\n",
                  pulses, locked_car ? 1 : 0,
                  lastLockPulseMs > 0 ? now - lastLockPulseMs : 0,
                  digitalRead(LOCK_DIODE_INPUT_PIN));
    Serial.println("pin log 32: " + String(analogRead(INTERIOR_LIGHT_PIN)));
    Serial.println("pin log 33: " + String(analogRead(INTERIOR_BACK_LIGHT_PIN)));
    Serial.println("pin log 34: " + String(analogRead(CONSOLE_BUTTON_PIN)));
  }

  digitalWrite(LED_CONVERTER_RELAY_PIN, !locked_car ? HIGH : LOW);

  delay(10);
}


void loop() {
  main_loop();
  //test_loop();
}