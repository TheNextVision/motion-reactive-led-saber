#include <cassert>
#include <iostream>
#include "ArduinoOTA.h"
#include "WebSocketsServer.h"
#include "app_ota.h"

uint32_t testNow=100;
uint32_t millis(){return testNow;}
TestEsp ESP;
TestUpdater Update;
ArduinoOTAClass *testOtaService=nullptr;
bool testHasOtaPartition=true;
DynamicJsonDocument status(){DynamicJsonDocument doc(1024);appOtaDescribe(doc.to<JsonObject>());return doc;}

int main(){
    WebSocketsServer socket;String error;
    assert(appOtaSetup() && !appOtaActive());
    assert(!appOtaRequest(true,"short",error));
    assert(appOtaRequest(true,"test-password-123",error));
    assert(appOtaActive() && status()["ota"]["pending"] == true);
    assert(!appOtaRequest(true,"anotherpass",error)); // One queued transition only.
    assert(!testOtaService); // No network/OTA calls on the main-loop request path.
    appOtaLoop(socket);
    assert(testOtaService && testOtaService->password=="test-password-123");
    assert(!testOtaService->mdns && !testOtaService->reboot);
    assert(status()["ota"]["seconds"] == 300);
    DynamicJsonDocument message(1024);assert(!deserializeJson(message,socket.messages.back().c_str()));
    assert(message["type"]=="ota" && message["ota"]["active"]==true);
    testNow+=300000;appOtaLoop(socket);
    assert(!appOtaActive() && !testOtaService); // Listener actually destroyed on timeout.

    assert(appOtaRequest(true,"test-password-123",error));appOtaLoop(socket);
    testOtaService->startCallback();assert(appOtaBusy());
    assert(!appOtaRequest(false,"",error)); // Transfer cannot be disabled midway.
    testNow+=300001;appOtaLoop(socket);assert(testOtaService && appOtaBusy());
    testOtaService->progressCallback(600,1000);assert(status()["ota"]["progress"]==60);
    testOtaService->errorCallback(OTA_RECEIVE_ERROR);assert(!appOtaBusy());
    assert(status()["ota"]["error"].as<String>().length()>0);
    appOtaLoop(socket);assert(!appOtaActive());

    assert(appOtaRequest(true,"test-password-123",error));appOtaLoop(socket);
    testOtaService->command=100;testOtaService->startCallback();assert(Update.aborted);
    testOtaService->errorCallback(OTA_END_ERROR);
    assert(status()["ota"]["error"].as<String>().find("Dateisystem")!=String::npos);
    assert(appOtaRequest(false,"",error));appOtaLoop(socket);
    assert(!appOtaActive());

    testHasOtaPartition=false;
    assert(appOtaRequest(true,"test-password-123",error));appOtaLoop(socket);
    assert(!appOtaActive() && status()["ota"]["error"].as<String>().length()>0);
    testHasOtaPartition=true;
    assert(appOtaRequest(true,"test-password-123",error));appOtaLoop(socket);
    testOtaService->startCallback();testOtaService->endCallback();
    assert(appOtaBusy() && status()["ota"]["progress"]==100);
    testNow+=1499;appOtaLoop(socket);assert(ESP.reboots==0);
    ++testNow;appOtaLoop(socket);assert(ESP.reboots==1);
    appOtaEnd();appOtaRelease();
    std::cout<<"OTA tests passed: queued ownership, password, timeout, busy lock, progress, failure, filesystem rejection, partition check and reboot grace.\n";
}
