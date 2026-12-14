#include <Arduino.h>
#include <esp_task_wdt.h>

#define DEBUG_MODE 1

#if DEBUG_MODE
    constexpr uint64_t FAN_PERIOD_SEC   = 12ULL;      
    constexpr uint64_t FAN_RUN_TIME_SEC = 3ULL;      
#endif

constexpr uint64_t US_PER_SEC       = 1000000ULL;
constexpr uint64_t FAN_PERIOD_US    = FAN_PERIOD_SEC * US_PER_SEC;
constexpr uint64_t FAN_RUN_TIME_US  = FAN_RUN_TIME_SEC * US_PER_SEC;

constexpr uint8_t FAN_PIN     = 5;  
constexpr uint8_t LED_ON_PIN  = 6;  
constexpr uint8_t LED_OFF_PIN = 7;  

constexpr bool FAN_ACTIVE_LOW = false;

constexpr uint32_t WDT_TIMEOUT_SEC = 10;

hw_timer_t* periodTimer = nullptr;
hw_timer_t* runTimer    = nullptr;

portMUX_TYPE timerMux = portMUX_INITIALIZER_UNLOCKED;

volatile bool isFanRunning      = false;
volatile bool stateChangedFlag  = false;
volatile bool retriggerBlocked  = false;

void IRAM_ATTR applyHardwareState(bool turnOn) {
    bool fanPinLevel = FAN_ACTIVE_LOW ? !turnOn : turnOn;
    digitalWrite(FAN_PIN, fanPinLevel ? HIGH : LOW);
    digitalWrite(LED_ON_PIN, turnOn ? HIGH : LOW);
    digitalWrite(LED_OFF_PIN, turnOn ? LOW : HIGH);
}

void IRAM_ATTR onRunTimer() {
    portENTER_CRITICAL_ISR(&timerMux);

    if (isFanRunning) {
        isFanRunning = false;
        applyHardwareState(false);
        timerAlarmDisable(runTimer);
        stateChangedFlag = true;
    }

    portEXIT_CRITICAL_ISR(&timerMux);
}

void IRAM_ATTR onPeriodTimer() {
    portENTER_CRITICAL_ISR(&timerMux);

    if (isFanRunning) {
        retriggerBlocked = true;
        portEXIT_CRITICAL_ISR(&timerMux);
        return;
    }

    isFanRunning = true;
    applyHardwareState(true);

    timerWrite(runTimer, 0);
    timerAlarmWrite(runTimer, FAN_RUN_TIME_US, false);
    timerAlarmEnable(runTimer);

    stateChangedFlag = true;
    portEXIT_CRITICAL_ISR(&timerMux);
}

void setup() {
    Serial.begin(115200);

    pinMode(FAN_PIN, OUTPUT);
    pinMode(LED_ON_PIN, OUTPUT);
    pinMode(LED_OFF_PIN, OUTPUT);
    applyHardwareState(false);

    runTimer = timerBegin(1, 80, true);
    timerAttachInterrupt(runTimer, &onRunTimer, true);
    timerAlarmDisable(runTimer);

    periodTimer = timerBegin(0, 80, true);
    timerAttachInterrupt(periodTimer, &onPeriodTimer, true);
    timerAlarmWrite(periodTimer, FAN_PERIOD_US, true); 

    onPeriodTimer();
    timerAlarmEnable(periodTimer);

    esp_task_wdt_init(WDT_TIMEOUT_SEC, true);
    esp_task_wdt_add(NULL);

    Serial.printf("Fan controller started! Period: %llu s, Run time: %llu s\n",
                  FAN_PERIOD_SEC, FAN_RUN_TIME_SEC);
}

void loop() {
    esp_task_wdt_reset();

    bool shouldLogState = false;
    bool currentState = false;
    bool wasBlocked = false;

    portENTER_CRITICAL(&timerMux);
    if (stateChangedFlag) {
        shouldLogState = true;
        currentState = isFanRunning;
        stateChangedFlag = false;
    }
    if (retriggerBlocked) {
        wasBlocked = true;
        retriggerBlocked = false;
    }
    portEXIT_CRITICAL(&timerMux);

    if (shouldLogState) {
        Serial.printf("[%lu s] Fan state: %s\n",
                      (unsigned long)(millis() / 1000UL),
                      currentState ? "ON" : "OFF");
    }

    if (wasBlocked) {
        Serial.printf("[%lu s] Warning: re-trigger ignored (fan already running)\n",
                      (unsigned long)(millis() / 1000UL));
    }
}