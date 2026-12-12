#include <Arduino.h>

#include "synapsense_ble.h"

namespace {
bool bleReady = false;
}

void setup() {
    Serial.begin(115200);
    bleReady = SynapSenseBle::begin();
    Serial.println(bleReady ? "Advertising as SynapSense. Send t to test BLE."
                            : "SynapSense BLE setup failed.");
}

void loop() {
    if (Serial.available() && Serial.read() == 't') {
        if (!bleReady) {
            Serial.println("BLE setup failed.");
        } else if (SynapSenseBle::publishEvent(SynapSenseBle::EventType::Test, millis())) {
            Serial.println("Test notification queued.");
        } else {
            Serial.println("Test notification not queued. Check pairing and subscription.");
        }
    }
    delay(1);
}
