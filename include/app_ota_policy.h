#pragma once
#include <stdint.h>
#include <stddef.h>

struct AppOtaWindow {
    static constexpr uint32_t DURATION_MS = 300000;
    bool enabled = false;
    uint32_t started = 0;
    void begin(uint32_t now) { enabled = true; started = now; }
    void end() { enabled = false; }
    uint32_t remaining(uint32_t now) const {
        const uint32_t age = now - started;
        return enabled && age < DURATION_MS ? DURATION_MS - age : 0;
    }
    static bool validPassword(const char *password) {
        if (!password) return false;
        size_t length = 0;
        for (; password[length]; ++length)
            if (length >= 64 || password[length] < 33 || password[length] > 126) return false;
        return length >= 8;
    }
};
