#include <Arduino.h>

constexpr uint8_t LED_RED_PIN    = 5;
constexpr uint8_t LED_YELLOW_PIN = 6;
constexpr uint8_t LED_GREEN_PIN  = 7;

// Длительность фаз (мс)
constexpr uint32_t GREEN_TIME_MS       = 5000;
constexpr uint32_t GREEN_BLINK_TIME_MS = 3000;  
constexpr uint32_t YELLOW_TIME_MS      = 2000;
constexpr uint32_t RED_TIME_MS         = 5000;
constexpr uint32_t RED_YELLOW_TIME_MS  = 2000;
constexpr uint32_t BLINK_INTERVAL_MS   = 500;

enum class TrafficState {
    GREEN,        
    GREEN_BLINK,  
    YELLOW,        
    RED,          
    RED_YELLOW,   
    YELLOW_BLINK   
};

TrafficState currentState = TrafficState::GREEN;
uint32_t stateStartTime   = 0;
uint32_t lastBlinkTime    = 0;
bool blinkLedOn           = false;

void setLights(bool red, bool yellow, bool green) {
    digitalWrite(LED_RED_PIN, red ? HIGH : LOW);
    digitalWrite(LED_YELLOW_PIN, yellow ? HIGH : LOW);
    digitalWrite(LED_GREEN_PIN, green ? HIGH : LOW);
}

void enterState(TrafficState nextState) {
    currentState   = nextState;
    stateStartTime = millis();
    lastBlinkTime  = stateStartTime;

    switch (currentState) {
        case TrafficState::GREEN:
            setLights(false, false, true);
            Serial.println("[STATE] GREEN");
            break;

        case TrafficState::GREEN_BLINK:
            blinkLedOn = false;
            setLights(false, false, false);
            Serial.println("[STATE] GREEN_BLINK");
            break;

        case TrafficState::YELLOW:
            setLights(false, true, false);
            Serial.println("[STATE] YELLOW");
            break;

        case TrafficState::RED:
            setLights(true, false, false);
            Serial.println("[STATE] RED");
            break;

        case TrafficState::RED_YELLOW:
            setLights(true, true, false);
            Serial.println("[STATE] RED + YELLOW");
            break;

        case TrafficState::YELLOW_BLINK:
            blinkLedOn = true;
            setLights(false, true, false);
            Serial.println("[STATE] YELLOW_BLINK (Special mode)");
            break;
    }
}

void handleSerialCommand() {
    while (Serial.available() > 0) {
        char cmd = static_cast<char>(Serial.read());
        if (cmd == 'm' || cmd == 'M') {
            if (currentState == TrafficState::YELLOW_BLINK) {
                enterState(TrafficState::RED);  
            } else {
                enterState(TrafficState::YELLOW_BLINK);
            }
        }
    }
}

void setup() {
    Serial.begin(115200);

    pinMode(LED_RED_PIN, OUTPUT);
    pinMode(LED_YELLOW_PIN, OUTPUT);
    pinMode(LED_GREEN_PIN, OUTPUT);

    Serial.println("Traffic light started (UA Traffic Rules).");
    Serial.println("Press 'm' in Serial Monitor to toggle YELLOW_BLINK mode.");

    enterState(TrafficState::GREEN);
}

void loop() {
    handleSerialCommand();

    uint32_t now     = millis();
    uint32_t elapsed = now - stateStartTime;

    switch (currentState) {
        case TrafficState::GREEN:
            if (elapsed >= GREEN_TIME_MS) {
                enterState(TrafficState::GREEN_BLINK);
            }
            break;

        case TrafficState::GREEN_BLINK:
            if (now - lastBlinkTime >= BLINK_INTERVAL_MS) {
                lastBlinkTime = now;
                blinkLedOn = !blinkLedOn;
                setLights(false, false, blinkLedOn);
            }
            if (elapsed >= GREEN_BLINK_TIME_MS) {
                enterState(TrafficState::YELLOW);
            }
            break;

        case TrafficState::YELLOW:
            if (elapsed >= YELLOW_TIME_MS) {
                enterState(TrafficState::RED);
            }
            break;

        case TrafficState::RED:
            if (elapsed >= RED_TIME_MS) {
                enterState(TrafficState::RED_YELLOW);
            }
            break;

        case TrafficState::RED_YELLOW:
            if (elapsed >= RED_YELLOW_TIME_MS) {
                enterState(TrafficState::GREEN);
            }
            break;

        case TrafficState::YELLOW_BLINK:
            if (now - lastBlinkTime >= BLINK_INTERVAL_MS) {
                lastBlinkTime = now;
                blinkLedOn = !blinkLedOn;
                setLights(false, blinkLedOn, false);
            }
            break;
    }
}