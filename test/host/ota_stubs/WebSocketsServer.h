#pragma once
#include <Arduino.h>
#include <vector>
class WebSocketsServer {
public:
    std::vector<String> messages;
    void broadcastTXT(const String &message) { messages.push_back(message); }
    void loop() {}
};
