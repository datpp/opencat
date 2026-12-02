// Compatibility layer for the LEDC API change in Arduino-ESP32 core 3.x (ESP-IDF 5).
//
// Core 2.x configured a channel first (ledcSetup), then bound a pin to it (ledcAttachPin),
// and wrote/read by channel. Core 3.x binds pin + frequency + resolution + channel in one
// call (ledcAttachChannel) and identifies outputs by pin.
//
// The helpers below keep the old channel-first call style working on both cores:
// ledcCompatSetup() remembers the requested frequency/resolution of a channel and applies it
// when (or if) a pin is attached to that channel.
#pragma once
#include <Arduino.h>

#if ESP_ARDUINO_VERSION_MAJOR >= 3

struct LedcCompatChannel {
  uint32_t freq = 0;
  uint8_t bits = 0;
  int pin = -1;
};

inline LedcCompatChannel &ledcCompatChannel(uint8_t channel) {
  static LedcCompatChannel table[16];  // inline function: one shared table for all translation units
  return table[channel & 0x0F];
}

// Old: double ledcSetup(channel, freq, bits). Returns the requested frequency.
inline double ledcCompatSetup(uint8_t channel, double freq, uint8_t bits) {
  LedcCompatChannel &c = ledcCompatChannel(channel);
  c.freq = (uint32_t)freq;
  c.bits = bits;
  if (c.pin >= 0) {  // already bound: re-apply the new timing
    ledcDetach(c.pin);
    ledcAttachChannel(c.pin, c.freq, c.bits, channel);
  }
  return freq;
}

// Old: void ledcAttachPin(pin, channel)
inline void ledcCompatAttachPin(uint8_t pin, uint8_t channel) {
  LedcCompatChannel &c = ledcCompatChannel(channel);
  c.pin = pin;
  ledcAttachChannel(pin, c.freq, c.bits, channel);
}

// Old: void ledcDetachPin(pin)
inline void ledcCompatDetachPin(uint8_t pin) {
  ledcDetach(pin);
  for (uint8_t ch = 0; ch < 16; ch++)
    if (ledcCompatChannel(ch).pin == pin)
      ledcCompatChannel(ch).pin = -1;
}

// Old: ledcWrite(channel, duty)
inline void ledcCompatWriteChannel(uint8_t channel, uint32_t duty) {
  ledcWriteChannel(channel, duty);
}

#else  // core 2.x: map straight to the original API

inline double ledcCompatSetup(uint8_t channel, double freq, uint8_t bits) {
  return ledcSetup(channel, freq, bits);
}
inline void ledcCompatAttachPin(uint8_t pin, uint8_t channel) {
  ledcAttachPin(pin, channel);
}
inline void ledcCompatDetachPin(uint8_t pin) {
  ledcDetachPin(pin);
}
inline void ledcCompatWriteChannel(uint8_t channel, uint32_t duty) {
  ledcWrite(channel, duty);
}

#endif
