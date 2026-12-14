#include <Arduino.h>

constexpr uint8_t BUTTON_PIN = 4;

volatile uint32_t interruptCounter = 0;

void IRAM_ATTR handleButtonInterrupt() {
    interruptCounter++;
}

void setup() {
    Serial.begin(115200);

    pinMode(BUTTON_PIN, INPUT_PULLUP);

    attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), handleButtonInterrupt, FALLING);
}

void loop() {
    static uint32_t lastPrintedCount = 0;

    uint32_t currentCount = interruptCounter;

    if (currentCount != lastPrintedCount) {
        Serial.print("Interrupt count: ");
        Serial.println(currentCount);
        lastPrintedCount = currentCount;
    }
}