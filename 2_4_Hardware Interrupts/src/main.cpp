#include <Arduino.h>

constexpr uint8_t BUTTON_PIN = 4;
constexpr uint32_t DEBOUNCE_DELAY_MS = 50;

volatile bool buttonInterruptFlag = false;

void IRAM_ATTR handleButtonInterrupt(){
  buttonInterruptFlag = true;
}

void setup() {
  Serial.begin(115200); 
  
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), handleButtonInterrupt, FALLING);
}

void loop() {
  static uint32_t pressCount = 0;
  static uint32_t lastValidTime = 0;

  if(buttonInterruptFlag){
    buttonInterruptFlag = false;
    
    uint32_t currentTime = millis();

    if(currentTime - lastValidTime >= DEBOUNCE_DELAY_MS) {
      lastValidTime = currentTime;
      pressCount++;

      Serial.print("Press count: ");
      Serial.println(pressCount);
    }
  }
}