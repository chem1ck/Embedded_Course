#include <Arduino.h>

constexpr uint8_t BUTTON_PIN = 4;
constexpr uint32_t DEBOUNCE_DELAY_MS = 50;

volatile bool buttonEvent = false;

void IRAM_ATTR handleButtonInterrupt(){
  buttonEvent = true;
}

void setup() {
  Serial.begin(115200); 
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), handleButtonInterrupt, FALLING);
}

void loop() {
  static uint32_t pressCount = 0;
  static uint32_t triggerTime = 0;
  static bool isWaitingDebounce = false;
  static bool isButtonPressed = false;

  if (buttonEvent) {
        buttonEvent = false;

        if (!isWaitingDebounce && !isButtonPressed) {
            isWaitingDebounce = true;
            triggerTime = millis();
        }
    }

    if (isWaitingDebounce && (millis() - triggerTime >= DEBOUNCE_DELAY_MS)) {
        isWaitingDebounce = false;

        if (digitalRead(BUTTON_PIN) == LOW) {
            if (!isButtonPressed) {
                isButtonPressed = true;
                pressCount++;

                Serial.print("Valid press: ");
                Serial.println(pressCount);
            }
        } else {
            isButtonPressed = false;
        }
    }

    if (!isWaitingDebounce && isButtonPressed && (digitalRead(BUTTON_PIN) == HIGH)) {
        isButtonPressed = false;
    }
}