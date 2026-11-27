#include <Arduino.h>

namespace {

struct Config {
  static constexpr uint8_t ledPin = LED_BUILTIN;
  static constexpr uint8_t buttonPin = 4;
  static constexpr uint32_t blinkIntervalMs = 1000;
  static constexpr uint32_t debounceIntervalMs = 50;
};

enum class LedState : uint8_t { Off, On };
enum class RunMode : uint8_t { Blink, SteadyOn, SteadyOff };

class Led {
 public:
  void init() const {
    pinMode(Config::ledPin, OUTPUT);
    set(LedState::Off);
  }

  void set(LedState state) const {
    digitalWrite(Config::ledPin, state == LedState::On ? HIGH : LOW);
  }
};

// The ISR only records an event. All state changes happen in loop().
volatile bool buttonEvent = false;

void IRAM_ATTR onButtonPress() { buttonEvent = true; }

Led& led() {
  static Led instance;
  return instance;
}

}  // namespace

void setup() {
  led().init();
  pinMode(Config::buttonPin, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(Config::buttonPin), onButtonPress, FALLING);
}

void loop() {
  static RunMode mode = RunMode::Blink;
  static LedState blinkState = LedState::Off;
  static uint32_t lastBlinkAt = 0;
  static uint32_t lastButtonAt = 0;

  const uint32_t now = millis();

  noInterrupts();
  const bool pressed = buttonEvent;
  buttonEvent = false;
  interrupts();

  if (pressed) {
    if (static_cast<uint32_t>(now - lastButtonAt) >= Config::debounceIntervalMs) {
      lastButtonAt = now;
      switch (mode) {
        case RunMode::Blink:
          mode = RunMode::SteadyOn;
          led().set(LedState::On);
          break;
        case RunMode::SteadyOn:
          mode = RunMode::SteadyOff;
          led().set(LedState::Off);
          break;
        case RunMode::SteadyOff:
          mode = RunMode::Blink;
          blinkState = LedState::Off;
          lastBlinkAt = now;
          led().set(blinkState);
          break;
      }
    }
  }

  if (mode == RunMode::Blink &&
      static_cast<uint32_t>(now - lastBlinkAt) >= Config::blinkIntervalMs) {
    lastBlinkAt = now;
    blinkState = blinkState == LedState::On ? LedState::Off : LedState::On;
    led().set(blinkState);
  }
}
