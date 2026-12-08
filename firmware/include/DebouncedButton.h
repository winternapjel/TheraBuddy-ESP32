#ifndef DEBOUNCED_BUTTON_H
#define DEBOUNCED_BUTTON_H

#include <Arduino.h>
#include "config.h"

// Tombol aktif LOW dengan debounce sederhana berbasis waktu.
// Mendukung pin dengan pull-up internal maupun pin input-only
// (GPIO34/36/39) yang mengandalkan pull-up eksternal di PCB.
class DebouncedButton {
public:
  void begin(uint8_t pin, bool useInternalPullup) {
    _pin = pin;
    pinMode(_pin, useInternalPullup ? INPUT_PULLUP : INPUT);
    _rawState = digitalRead(_pin);
    _stableState = _rawState;
    _lastChangeMs = millis();
  }

  // Panggil setiap loop(). Mengembalikan true tepat sekali saat
  // tombol baru saja ditekan (transisi ke LOW).
  bool update() {
    bool reading = digitalRead(_pin);
    unsigned long now = millis();

    if (reading != _rawState) {
      _rawState = reading;
      _lastChangeMs = now;
    }

    bool justPressed = false;
    if ((now - _lastChangeMs) > DEBOUNCE_MS && _rawState != _stableState) {
      _stableState = _rawState;
      if (_stableState == LOW) {
        justPressed = true;
      }
    }
    return justPressed;
  }

  // Status stabil saat ini, dipakai untuk tombol dengan logika
  // "tahan" seperti Voice Record.
  bool isPressed() const {
    return _stableState == LOW;
  }

private:
  uint8_t _pin = 0;
  bool _rawState = HIGH;
  bool _stableState = HIGH;
  unsigned long _lastChangeMs = 0;
};

#endif // DEBOUNCED_BUTTON_H
