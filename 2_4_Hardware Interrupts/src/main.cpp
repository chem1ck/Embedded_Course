#include <Arduino.h>

constexpr uint8_t BUTTON_PIN = 4;
constexpr uint32_t POLL_INTERVAL_MS = 10;   
constexpr uint32_t DEBOUNCE_TIME_MS = 50;   

enum class ButtonState {
    RELEASED,         
    DEBOUNCE_PRESS,   
    PRESSED,          
    DEBOUNCE_RELEASE  
};

void setup() {
    Serial.begin(115200);
    Serial.println("Board started (Polling FSM)!");

    pinMode(BUTTON_PIN, INPUT_PULLUP);
}

void loop() {
    static uint32_t lastPollTime = 0;
    static uint32_t stateEnterTime = 0;
    static uint32_t pressCount = 0;
    static ButtonState state = ButtonState::RELEASED;

    uint32_t currentTime = millis();

    if (currentTime - lastPollTime < POLL_INTERVAL_MS) {
        return;
    }
    lastPollTime = currentTime;

    bool isPinLow = (digitalRead(BUTTON_PIN) == LOW);

    switch (state) {
        case ButtonState::RELEASED:
            if (isPinLow) {
                state = ButtonState::DEBOUNCE_PRESS;
                stateEnterTime = currentTime;
            }
            break;

        case ButtonState::DEBOUNCE_PRESS:
            if (!isPinLow) {
                state = ButtonState::RELEASED;
            } else if (currentTime - stateEnterTime >= DEBOUNCE_TIME_MS) {
                state = ButtonState::PRESSED;
                pressCount++;

                Serial.print("Confirmed press: ");
                Serial.println(pressCount);
            }
            break;

        case ButtonState::PRESSED:
            if (!isPinLow) {
                state = ButtonState::DEBOUNCE_RELEASE;
                stateEnterTime = currentTime;
            }
            break;

        case ButtonState::DEBOUNCE_RELEASE:
            if (isPinLow) {
                state = ButtonState::PRESSED;
            } else if (currentTime - stateEnterTime >= DEBOUNCE_TIME_MS) {
                state = ButtonState::RELEASED;
            }
            break;
    }
}