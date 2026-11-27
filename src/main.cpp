#include <Arduino.h>

struct Config {
    static constexpr uint8_t ButtonPin = 0;
    static constexpr uint8_t LedPin = LED_BUILTIN;

    static constexpr unsigned long BlinkIntervalMs = 1000;
    static constexpr unsigned long DebounceMs = 40;
    static constexpr unsigned long SerialBaud = 115200;
};

enum class LedState {
    Off,
    On
};

enum class LedMode {
    Blink,
    SteadyOn,
    SteadyOff
};

// Єдина глобальна змінна для обміну між ISR та loop().
volatile bool buttonEvent = false;

void onButtonChange() {
    // ISR лише повідомляє про зміну сигналу.
    buttonEvent = true;
}

void setLed(LedState state) {
    digitalWrite(Config::LedPin, state == LedState::On ? HIGH : LOW);
}

void setup() {
    Serial.begin(Config::SerialBaud);

    pinMode(Config::LedPin, OUTPUT);
    setLed(LedState::Off);

    pinMode(Config::ButtonPin, INPUT_PULLUP);

    // Реагуємо на натискання, і відпускання.
    attachInterrupt(digitalPinToInterrupt(Config::ButtonPin), onButtonChange, CHANGE);

    Serial.println("Ready. Press the button.");
}

void loop() {
    static LedMode mode = LedMode::Blink;
    static LedState ledState = LedState::Off;
    static unsigned long lastBlinkAt = 0;

    // Час обробки останньої події від кнопки.
    // Від нього відраховуємо 40 мс для перевірки антидребезгу.
    static unsigned long lastChangeAt = 0;

    // Останній прочитаний рівень кнопки, ще не підтверджений антидребезгом.
    // HIGH — відпущена, LOW — натиснута.
    static int rawButtonState = HIGH;

    // Підтверджений стан кнопки після перевірки антидребезгу.
    // Порівнюємо з rawButtonState, щоб виявити нове натискання або відпускання.
    static int stableButtonState = HIGH;

    // захищаємо читання та скидання прапорця.
    // До цієї ділянки переривання ввімкнені.
    noInterrupts();
    const bool eventDetected = buttonEvent;
    buttonEvent = false;
    interrupts();

    const unsigned long now = millis();

    // An interrupt marks an edge. Debounce and mode changes stay in loop().
    if (eventDetected) {
        rawButtonState = digitalRead(Config::ButtonPin);
        lastChangeAt = now;
    }

    // Приймаємо новий стан після 40 мс без нових подій.
    if (rawButtonState != stableButtonState && now - lastChangeAt >= Config::DebounceMs) {

        stableButtonState = rawButtonState;

        // LOW is a confirmed press; release only updates the stable state.
        if (stableButtonState == LOW) {
            switch (mode) {
                case LedMode::Blink:
                    mode = LedMode::SteadyOn;
                    ledState = LedState::On;
                    break;
                case LedMode::SteadyOn:
                    mode = LedMode::SteadyOff;
                    ledState = LedState::Off;
                    break;
                case LedMode::SteadyOff:
                    mode = LedMode::Blink;
                    ledState = LedState::Off;
                    lastBlinkAt = now;
                    break;
            }
            setLed(ledState);
        }
    }

    if (mode == LedMode::Blink && now - lastBlinkAt >= Config::BlinkIntervalMs) {
        lastBlinkAt = now;
        ledState = (ledState == LedState::On) ? LedState::Off : LedState::On;
        setLed(ledState);
    }
}