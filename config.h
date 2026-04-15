#ifndef CONFIG_H
#define CONFIG_H

// ====== Hardware Pins ======
#define DATA_PIN_DASH        5
#define DATA_PIN_UNDER       4
#define INTERIOR_LIGHT_PIN        32    // Analog input – sníma interiérové svetlo
#define INTERIOR_BACK_LIGHT_PIN   33    // Analog input – sníma zadné svetlo (nepoužíva sa, ale je připravené pro budoucí rozšíření)
#define CONSOLE_BUTTON_PIN        34     // Tlačidlo pro přepínání profilů
#define LED_CONVERTER_RELAY_PIN   22
#define LOCK_DIODE_INPUT_PIN      35     // Detekce zámku dveří 

// ====== LED Counts ======
#define NUM_LEDS_DASH       140
#define NUM_LEDS_UNDER      40
#define DASH_CENTER         70    // Stred pre efekty (medzi ľavou a pravou časťou)
#define UNDER_CENTER        20

// ====== Lock FSM Timing ======
// Oneskorenie medzi vypnutím pásku a vypnutím zdroja (zamykanie)
// a medzi zapnutím zdroja a zapnutím pásku (odomykanie)
#define LOCK_RELAY_DELAY_MS 500

// ====== Lock Diode ISR – filtrovanie impulzov ======
// Signál je aktívne LOW: normálne HIGH, pri impulze ide ku zemi.
// Platný impulz musí trvať aspoň LOCK_MIN_PULSE_MS (kratšie = šum).
// LOCK_ISR_DEBOUNCE_MS: minimálna medzera medzi dvoma počítanými impulzmi
// (reálne impulzy zamku sú od seba ≥ 200 ms, takže 150 ms bezpečne prepustí
//  všetky platné a zároveň odmietne šumové opakovania v rámci jedného burstu).
#define LOCK_MIN_PULSE_MS    15   // ms – kratší impulz = šum, ignoruj
#define LOCK_ISR_DEBOUNCE_MS 150  // ms – minimálna medzera medzi impulzmi

// ====== Interior Light Detection ======
#define INTERIOR_THRESHOLD  2000  // ADC prah (0-4095), uprav podľa senzora

// ====== WiFi Access Point ======
#define AP_SSID             "CarLights"
#define AP_PASSWORD         "carlights123"
#define AP_CHANNEL          1
#define AP_MAX_CONN         4

// ====== LED Segment ======
struct LedSegment {
  uint16_t startIdx;
  uint16_t endIdx;
  bool     reversed;
};

// Pôvodná konfigurácia zachovaná tu:
const LedSegment DASH_LEFT   = {  0,  9, false };
const LedSegment DASH_RIGHT  = { 10, 19, true  };
const LedSegment UNDER_LEFT  = {  0, 19, false };
const LedSegment UNDER_RIGHT = { 20, 39, true  };

// ====== Transition Effect (zapínací efekt) ======
enum TransitionEffect : uint8_t {
  EFF_INSTANT     = 0,   // Okamžité zapnutie
  EFF_LINEAR      = 1,   // Plynulé rozsvietenie
  EFF_FROM_CENTER = 2,   // Od stredu von
  EFF_FROM_EDGES  = 3,   // Od krajov do stredu
  EFF_WAVE        = 4,   // Vlna zľava doprava
  EFF_TRANSITION_COUNT = 5
};

// ====== Continuous Effect (bežiaci efekt) ======
enum ContinuousEffect : uint8_t {
  CONT_NONE        = 0,
  CONT_BREATHING   = 1,    // Dýchanie
  CONT_RAINBOW     = 2,    // Dúhy (rozprestreno po páse)
  CONT_SOLID_HUE   = 3,    // Všetky LEDky rovnaká farba, cykluje cez spektrum
  CONT_COUNT       = 4
};

// ====== Dash Mode ======
enum DashMode : uint8_t {
  DASH_OFF  = 0,
  DASH_ON   = 1,
  DASH_AUTO = 2          // Automaticky podľa interiérového svetla
};

// ====== Settings (uložené v NVS) ======
struct LightSettings {
  uint8_t  dashMode;            // DashMode
  uint8_t  underOn;             // 0 / 1
  uint8_t  ambientBrightness;   // 0-255
  uint8_t  interiorBrightness;  // 0-255 (jas pri rozsvietenom interiéri)
  uint8_t  colorR;
  uint8_t  colorG;
  uint8_t  colorB;
  uint8_t  cctMode;             // 1 = biela / CCT, 0 = RGB farba
  uint16_t cctKelvin;           // 1800-7600
  uint8_t  transitionEffect;    // TransitionEffect
  uint16_t transitionDuration;  // ms (100-5000)
  uint8_t  continuousEffect;    // ContinuousEffect
  uint8_t  continuousSpeed;     // 1-10 (rýchlosť breathing/rainbow)
  uint8_t  rainbowHueRange;     // 5-100 % (šírka zobrazeného HUE spektra)
};

// ====== Profiles ======
#define MAX_PROFILES     8
#define PROFILE_NAME_MAX 24

struct Profile {
  char          name[PROFILE_NAME_MAX];
  LightSettings settings;
  bool          used;
};

// ====== Default Settings ======
const LightSettings DEFAULT_SETTINGS = {
  DASH_AUTO,        // dashMode – auto podľa interiéru
  1,                // underOn
  50,              // ambientBrightness
  150,              // interiorBrightness
  0, 120, 255,      // RGB – modrá
  0,                // cctMode (RGB)
  4500,             // cctKelvin
  EFF_LINEAR,       // transitionEffect
  800,              // transitionDuration
  CONT_NONE,        // continuousEffect
  5,                // continuousSpeed (1-10)
  100               // rainbowHueRange (100 = celé spektrum)
};

// ====== Animation State ======
struct AnimState {
  bool     active;
  bool     turningOn;   // true = zapínam, false = vypínam
  uint32_t startTime;
  float    progress;    // 0.0 – 1.0
};

#endif // CONFIG_H
