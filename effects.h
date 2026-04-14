#ifndef EFFECTS_H
#define EFFECTS_H

#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <math.h>
#include "config.h"

#ifndef PI
#define PI 3.14159265358979323846f
#endif

// ==================== POMOCNÉ FUNKCIE ====================

// Škálovanie farby podľa jasu (0-255)
inline uint32_t scaleColor(uint32_t c, uint8_t scale) {
  uint8_t r = (uint8_t)(c >> 16);
  uint8_t g = (uint8_t)(c >> 8);
  uint8_t b = (uint8_t)(c);
  return Adafruit_NeoPixel::Color(
    (uint8_t)((r * (uint16_t)scale) / 255),
    (uint8_t)((g * (uint16_t)scale) / 255),
    (uint8_t)((b * (uint16_t)scale) / 255)
  );
}

// Blend medzi dvoma farbami (mix 0=c1, 255=c2)
inline uint32_t blendColors(uint32_t c1, uint32_t c2, uint8_t mix) {
  uint8_t inv = 255 - mix;
  uint8_t r1 = (uint8_t)(c1 >> 16), g1 = (uint8_t)(c1 >> 8), b1 = (uint8_t)(c1);
  uint8_t r2 = (uint8_t)(c2 >> 16), g2 = (uint8_t)(c2 >> 8), b2 = (uint8_t)(c2);
  return Adafruit_NeoPixel::Color(
    (uint8_t)((r1 * inv + r2 * mix) / 255),
    (uint8_t)((g1 * inv + g2 * mix) / 255),
    (uint8_t)((b1 * inv + b2 * mix) / 255)
  );
}

// ==================== CCT → RGB ====================

uint32_t cctToColor(uint16_t kelvin) {
  float k = constrain((int)kelvin, 1800, 7600) / 100.0f;
  float r, g, b;

  if (k <= 66) r = 255;
  else          r = 329.698727446f * powf(k - 60, -0.1332047592f);

  if (k <= 66) g = 99.4708025861f * logf(k) - 161.1195681661f;
  else          g = 288.1221695283f * powf(k - 60, -0.0755148492f);

  if (k >= 66)      b = 255;
  else if (k <= 19)  b = 0;
  else               b = 138.5177312231f * logf(k - 10) - 305.0447927307f;

  return Adafruit_NeoPixel::Color(
    (uint8_t)constrain(r, 0.0f, 255.0f),
    (uint8_t)constrain(g, 0.0f, 255.0f),
    (uint8_t)constrain(b, 0.0f, 255.0f)
  );
}

// ==================== CIEĽOVÁ FARBA ====================

uint32_t getTargetColor(const LightSettings& s, uint8_t brightness) {
  uint32_t baseColor;
  if (s.cctMode) {
    baseColor = cctToColor(s.cctKelvin);
  } else {
    baseColor = Adafruit_NeoPixel::Color(s.colorR, s.colorG, s.colorB);
  }
  return scaleColor(baseColor, brightness);
}

// ==================== TRANSITION EFFECTS ====================

// mirroredCenter = true: fyzicky pás je zapojený 69→0 | 70→139
//   (index 0 aj 70 sú pri konektore v strede; hrany sú 0 a 139)
void applyTransition(Adafruit_NeoPixel& strip, int numLeds, int centerIdx,
                     uint32_t targetColor, float progress, TransitionEffect effect,
                     uint32_t baseColor = 0, bool invertSpatial = false,
                     bool mirroredCenter = false) {
  // Clamp
  if (progress <= 0.0f) {
    for (int i = 0; i < numLeds; i++) strip.setPixelColor(i, baseColor);
    return;
  }
  if (progress >= 1.0f) progress = 1.0f;

  // Pri stmavení môžeme chcieť invertovať priestorový smer efektu
  if (invertSpatial) {
    if (effect == EFF_FROM_CENTER)      effect = EFF_FROM_EDGES;
    else if (effect == EFF_FROM_EDGES) effect = EFF_FROM_CENTER;
  }

  switch (effect) {

    // --- Okamžité ---
    case EFF_INSTANT:
      for (int i = 0; i < numLeds; i++)
        strip.setPixelColor(i, blendColors(baseColor, targetColor, 255));
      break;

    // --- Lineárne stmievanie ---
    case EFF_LINEAR: {
      uint8_t mix = (uint8_t)(progress * 255);
      uint32_t c = blendColors(baseColor, targetColor, mix);
      for (int i = 0; i < numLeds; i++) strip.setPixelColor(i, c);
      break;
    }

    // --- Od stredu von ---
    case EFF_FROM_CENTER: {
      float maxDist = mirroredCenter ? (float)centerIdx
                     : (float)max(centerIdx, numLeds - 1 - centerIdx);
      float reach   = progress * (maxDist + 3.0f);
      for (int i = 0; i < numLeds; i++) {
        float dist = mirroredCenter
          ? (i < centerIdx ? (float)i : (float)(i - centerIdx))
          : fabsf((float)i - (float)centerIdx);
        if (dist <= reach) {
          float edge = min(1.0f, reach - dist);
          uint8_t mix = (uint8_t)(edge * 255);
          strip.setPixelColor(i, blendColors(baseColor, targetColor, mix));
        } else {
          strip.setPixelColor(i, baseColor);
        }
      }
      break;
    }

    // --- Od krajov do stredu ---
    case EFF_FROM_EDGES: {
      float maxDist = mirroredCenter ? (float)centerIdx
                     : (float)(numLeds / 2);
      float reach   = progress * (maxDist + 3.0f);
      for (int i = 0; i < numLeds; i++) {
        float distFromEdge = mirroredCenter
          ? (i < centerIdx ? (float)(centerIdx - 1 - i) : (float)(numLeds - 1 - i))
          : (float)min(i, numLeds - 1 - i);
        if (distFromEdge <= reach) {
          float edge = min(1.0f, reach - distFromEdge);
          uint8_t mix = (uint8_t)(edge * 255);
          strip.setPixelColor(i, blendColors(baseColor, targetColor, mix));
        } else {
          strip.setPixelColor(i, baseColor);
        }
      }
      break;
    }

    // --- Vlna (sweep zľava doprava) ---
    case EFF_WAVE: {
      int headPos = (int)(progress * (float)(numLeds + 4)) - 2;
      for (int i = 0; i < numLeds; i++) {
        // mirroredCenter: fyzická poloha: ľavá hrana=0, pravá hrana=numLeds-1
        //   strip index i < centerIdx  → physPos = centerIdx-1-i
        //   strip index i >= centerIdx → physPos = i
        int physPos = mirroredCenter
          ? (i < centerIdx ? (centerIdx - 1 - i) : i)
          : i;
        int idx = invertSpatial ? (numLeds - 1 - physPos) : physPos;
        if (idx < headPos - 2) {
          // Za vlnou – cieľová farba (plne zmixovaná)
          strip.setPixelColor(i, blendColors(baseColor, targetColor, 255));
        } else if (idx <= headPos) {
          // Hlava vlny – biely záblesk
          int dist = headPos - idx;
          uint8_t w = (dist == 0) ? 255 : (dist == 1) ? 180 : 100;
          uint32_t white = Adafruit_NeoPixel::Color(w, w, w);
          uint32_t tgt = blendColors(baseColor, targetColor, 200);
          strip.setPixelColor(i, blendColors(tgt, white, 140));
        } else if (idx <= headPos + 3) {
          // Pred vlnou – jemný náhľad
          float fade = 1.0f - (float)(idx - headPos) / 4.0f;
          uint8_t hint = (uint8_t)(fade * fade * 60);
          uint32_t tgt = scaleColor(targetColor, hint);
          strip.setPixelColor(i, blendColors(baseColor, tgt, 200));
        } else {
          strip.setPixelColor(i, baseColor);
        }
      }
      break;
    }

    default:
      for (int i = 0; i < numLeds; i++) strip.setPixelColor(i, blendColors(baseColor, targetColor, 255));
      break;
  }
}

// ==================== CONTINUOUS EFFECTS ====================

// Dýchanie – sinusoida jasu
void applyBreathing(Adafruit_NeoPixel& strip, int numLeds,
                    uint32_t baseColor, uint32_t timeMs, uint8_t speed = 5) {
  uint32_t periodMs = 10000 / max((uint8_t)1, speed);   // speed=1:10s, speed=5:2s, speed=10:1s
  float phase  = (float)(timeMs % periodMs) / (float)periodMs;
  float breath = (sinf(phase * 2.0f * PI) + 1.0f) / 2.0f;   // 0.0–1.0
  breath = 0.15f + breath * 0.85f;                            // min jas 15 %
  uint32_t c = scaleColor(baseColor, (uint8_t)(breath * 255));
  for (int i = 0; i < numLeds; i++) strip.setPixelColor(i, c);
}

// Dúha
void applyRainbow(Adafruit_NeoPixel& strip, int numLeds,
                  uint8_t brightness, uint32_t timeMs,
                  bool mirroredCenter = false, int centerIdx = 0,
                  uint8_t speed = 5, uint8_t hueRange = 100) {
  // speed: 1=~9s/cyklus, 5=~1.9s, 10=~0.9s
  uint16_t baseHue  = (uint16_t)(((uint32_t)timeMs * speed * 7UL) % 65536UL);
  // hueRange: 5-100 %; 100 = celé spektrum (65536 krokov)
  uint16_t hueSpan  = (uint16_t)((uint32_t)65536 * hueRange / 100);
  for (int i = 0; i < numLeds; i++) {
    // Fyzická pozícia: pri mirroredCenter je ľavá strana zapojená odzadu
    //   i < centerIdx → physPos = centerIdx-1-i  (i=69→0, i=0→69)
    //   i >= centerIdx → physPos = i              (i=70→70, i=139→139)
    int physPos = (mirroredCenter && centerIdx > 0 && i < centerIdx)
                  ? (centerIdx - 1 - i)
                  : i;
    uint16_t hue = baseHue + (uint16_t)((uint32_t)physPos * hueSpan / numLeds);
    uint32_t c   = Adafruit_NeoPixel::ColorHSV(hue, 255, brightness);
    strip.setPixelColor(i, Adafruit_NeoPixel::gamma32(c));
  }
}

// Single color – všetky LEDky rovnaká farba, pomaly cykluje spektrum
void applySolidHue(Adafruit_NeoPixel& strip, int numLeds,
                   uint8_t brightness, uint32_t timeMs, uint8_t speed = 5) {
  uint16_t hue = (uint16_t)(((uint32_t)timeMs * speed * 7UL) % 65536UL);
  uint32_t c   = Adafruit_NeoPixel::gamma32(Adafruit_NeoPixel::ColorHSV(hue, 255, brightness));
  for (int i = 0; i < numLeds; i++) strip.setPixelColor(i, c);
}

#endif // EFFECTS_H
