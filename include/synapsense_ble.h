#pragma once

#include <stdint.h>

namespace SynapSenseBle {

enum class EventType : uint8_t {
    Test = 0,
    SuspectedSeizure = 1,
};

bool begin();
// Call from the main loop. Returns true if a notification was queued.
bool publishEvent(EventType type, uint32_t uptimeMs);

}  // namespace SynapSenseBle
