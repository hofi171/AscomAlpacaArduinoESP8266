#ifndef EXTENDED_GPIO_H
#define EXTENDED_GPIO_H

#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_MCP23X17.h>

static const int MCP23017_PIN_BASE = 100;
static const int MCP23017_PIN_COUNT = 16;

class ExtendedGPIO {
private:
  Adafruit_MCP23X17 expander;
  bool available;

public:
  ExtendedGPIO() : available(false) {}

  bool begin(int sdaPin, int sclPin, uint8_t address = 0x20) {
    Wire.begin(sdaPin, sclPin);
    available = expander.begin_I2C(address, &Wire);
    return available;
  }

  bool isAvailable() const {
    return available;
  }

  void pinMode(int pin, uint8_t mode) {
    if (available && isMCP23017Pin(pin)) {
      expander.pinMode(pin - MCP23017_PIN_BASE, mode);
    }
  }

  void digitalWrite(int pin, uint8_t value) {
    if (available && isMCP23017Pin(pin)) {
      expander.digitalWrite(pin - MCP23017_PIN_BASE, value);
    }
  }

  int digitalRead(int pin) {
    if (!available || !isMCP23017Pin(pin)) return HIGH;
    return expander.digitalRead(pin - MCP23017_PIN_BASE);
  }

  static bool isMCP23017Pin(int pin) {
    return pin >= MCP23017_PIN_BASE && pin < MCP23017_PIN_BASE + MCP23017_PIN_COUNT;
  }
};

extern ExtendedGPIO extendedGPIO;

inline bool isMCP23017Pin(int pin) {
  return ExtendedGPIO::isMCP23017Pin(pin);
}

inline void extendedPinMode(int pin, uint8_t mode) {
  if (isMCP23017Pin(pin)) {
    extendedGPIO.pinMode(pin, mode);
  } else {
    pinMode(pin, mode);
  }
}

inline void extendedDigitalWrite(int pin, uint8_t value) {
  if (isMCP23017Pin(pin)) {
    extendedGPIO.digitalWrite(pin, value);
  } else {
    digitalWrite(pin, value);
  }
}

inline int extendedDigitalRead(int pin) {
  if (isMCP23017Pin(pin)) return extendedGPIO.digitalRead(pin);
  return digitalRead(pin);
}

#endif
