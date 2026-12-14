#pragma once

#include <stdint.h>

// A device associated with the access point keeps the session open without any
// time limit. Without a connected device the session closes after NO_CLIENT_MS,
// counted from the start or from the last disconnect. Unsigned subtraction keeps
// the countdown correct across millis() rollover.
struct AppSession {
    static constexpr uint32_t NO_CLIENT_MS = 180000;
    static constexpr uint32_t UNLIMITED = 0xFFFFFFFFu;
    uint32_t lastClientSeen = 0;
    bool clientConnected = false;

    void begin(uint32_t now) {
        lastClientSeen = now;
        clientConnected = false;
    }
    void setClientConnected(bool connected, uint32_t now) {
        if (connected == clientConnected) return;
        clientConnected = connected;
        if (!connected) lastClientSeen = now; // Reconnect grace begins at the disconnect.
    }
    // OTA keeps its own five-minute window open even if the phone drops off.
    void extendGrace(uint32_t now) {
        if (!clientConnected) lastClientSeen = now;
    }
    uint32_t remaining(uint32_t now) const {
        if (clientConnected) return UNLIMITED;
        const uint32_t idle = now - lastClientSeen;
        return idle < NO_CLIENT_MS ? NO_CLIENT_MS - idle : 0;
    }
};
