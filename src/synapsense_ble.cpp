#include "synapsense_ble.h"

#include <Arduino.h>
#include <bluefruit.h>

namespace {

// Bluefruit expects 128-bit UUID bytes in little-endian order.
// Service: e72f8c10-3a57-4f35-ae67-3ddc53040d8b
// Event:   e72f8c11-3a57-4f35-ae67-3ddc53040d8b
const uint8_t serviceUuid[] = {
    0x8b, 0x0d, 0x04, 0x53, 0xdc, 0x3d, 0x67, 0xae,
    0x35, 0x4f, 0x57, 0x3a, 0x10, 0x8c, 0x2f, 0xe7,
};
const uint8_t eventUuid[] = {
    0x8b, 0x0d, 0x04, 0x53, 0xdc, 0x3d, 0x67, 0xae,
    0x35, 0x4f, 0x57, 0x3a, 0x11, 0x8c, 0x2f, 0xe7,
};

constexpr uint8_t protocolVersion = 1;
constexpr uint8_t noEvent = 0xff;
constexpr uint16_t packetSize = 6;

BLEService service(serviceUuid);
BLECharacteristic eventCharacteristic(eventUuid);

}  // namespace

namespace SynapSenseBle {

bool begin() {
    if (!Bluefruit.begin()) {
        return false;
    }

    Bluefruit.setName("SynapSense");

    if (service.begin() != ERROR_NONE) {
        return false;
    }
    eventCharacteristic.setProperties(CHR_PROPS_READ | CHR_PROPS_NOTIFY);
    eventCharacteristic.setPermission(SECMODE_ENC_NO_MITM, SECMODE_NO_ACCESS);
    eventCharacteristic.setFixedLen(packetSize);
    if (eventCharacteristic.begin() != ERROR_NONE) {
        return false;
    }

    const uint8_t initialValue[packetSize] = {protocolVersion, noEvent, 0, 0, 0, 0};
    if (eventCharacteristic.write(initialValue, sizeof(initialValue)) != sizeof(initialValue)) {
        return false;
    }

    if (!Bluefruit.Advertising.addFlags(BLE_GAP_ADV_FLAGS_LE_ONLY_GENERAL_DISC_MODE) ||
        !Bluefruit.Advertising.addService(service) ||
        !Bluefruit.ScanResponse.addName()) {
        return false;
    }
    Bluefruit.Advertising.restartOnDisconnect(true);
    Bluefruit.Advertising.setInterval(32, 244);
    Bluefruit.Advertising.setFastTimeout(30);
    return Bluefruit.Advertising.start(0);
}

bool publishEvent(EventType type, uint32_t uptimeMs) {
    // Version, event type, then milliseconds since boot as a little-endian uint32.
    const uint8_t packet[packetSize] = {
        protocolVersion,
        static_cast<uint8_t>(type),
        static_cast<uint8_t>(uptimeMs),
        static_cast<uint8_t>(uptimeMs >> 8),
        static_cast<uint8_t>(uptimeMs >> 16),
        static_cast<uint8_t>(uptimeMs >> 24),
    };
    if (eventCharacteristic.write(packet, sizeof(packet)) != sizeof(packet)) {
        return false;
    }

    const uint16_t connectionHandle = Bluefruit.connHandle();
    if (connectionHandle == BLE_CONN_HANDLE_INVALID) {
        return false;
    }

    BLEConnection* connection = Bluefruit.Connection(connectionHandle);
    return connection && connection->secured() &&
           eventCharacteristic.notifyEnabled(connectionHandle) &&
           eventCharacteristic.notify(connectionHandle, packet, sizeof(packet));
}

}  // namespace SynapSenseBle
