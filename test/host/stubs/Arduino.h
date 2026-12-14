#pragma once
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <string>
#include <cstdio>

using byte = uint8_t;
class String : public std::string {
public:
    using std::string::string;
    String() = default;
    String(const std::string &value) : std::string(value) {}
    bool isEmpty() const { return empty(); }
    void trim() {
        const auto start = find_first_not_of(" \n\r\t");
        if (start == npos) { clear(); return; }
        *this = substr(start, find_last_not_of(" \n\r\t") - start + 1);
    }
    String substring(size_t start, size_t end = npos) const { return substr(start, end == npos ? npos : end - start); }
    bool concat(const char *value, size_t size) { append(value, size); return true; }
    bool concat(const char *value) { append(value); return true; }
};
inline uint32_t esp_random() { static uint32_t counter = 1234; return ++counter; }
uint32_t millis();
struct TestEsp { unsigned reboots=0; void restart(){++reboots;} };
extern TestEsp ESP;

