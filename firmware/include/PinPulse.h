#ifndef PIN_PULSE_H
#define PIN_PULSE_H

#include <Arduino.h>

// Menghasilkan pulsa LOW singkat pada sebuah pin secara non-blocking.
// Dipakai untuk trigger PLYE pada ISD1820 (play).
class PinPulse {
public:
  void begin(uint8_t pin) {
    _pin = pin;
    pinMode(_pin, OUTPUT);
    digitalWrite(_pin, HIGH);
  }

  void trigger(unsigned long durationMs) {
    digitalWrite(_pin, LOW);
    _active = true;
    _startMs = millis();
    _durationMs = durationMs;
  }

  // Panggil setiap loop().
  void update() {
    if (_active && (millis() - _startMs >= _durationMs)) {
      digitalWrite(_pin, HIGH);
      _active = false;
    }
  }

  bool isActive() const {
    return _active;
  }

private:
  uint8_t _pin = 0;
  bool _active = false;
  unsigned long _startMs = 0;
  unsigned long _durationMs = 0;
};

#endif // PIN_PULSE_H
