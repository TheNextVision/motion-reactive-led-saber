"""Exercise the real diagnostics implementation with RTC/NVS hardware stubs."""
from pathlib import Path
import shutil
import subprocess

root = Path(__file__).resolve().parents[1]
work = root / '.pio/host-tests/runtime-diagnostics'
work.mkdir(parents=True, exist_ok=True)
(work / 'esp_attr.h').write_text('#pragma once\n#define RTC_NOINIT_ATTR\n')
(work / 'esp_system.h').write_text('''#pragma once
enum esp_reset_reason_t { ESP_RST_UNKNOWN, ESP_RST_POWERON, ESP_RST_EXT, ESP_RST_SW,
 ESP_RST_PANIC, ESP_RST_INT_WDT, ESP_RST_TASK_WDT, ESP_RST_WDT, ESP_RST_DEEPSLEEP, ESP_RST_BROWNOUT };
inline esp_reset_reason_t reason = ESP_RST_POWERON;
inline esp_reset_reason_t esp_reset_reason() { return reason; }
''')
(work / 'Preferences.h').write_text('''#pragma once
#include <vector>
#include <cstring>
inline std::vector<unsigned char> flash;
inline unsigned writes = 0, writableOpens = 0;
class Preferences {
public:
 bool begin(const char *, bool readOnly) { if (!readOnly) ++writableOpens; return true; }
 size_t getBytesLength(const char *) { return flash.size(); }
 size_t getBytes(const char *, void *p, size_t n) { if(flash.size()!=n)return 0; memcpy(p,flash.data(),n);return n; }
 size_t putBytes(const char *, const void *p, size_t n) { ++writes;auto b=(const unsigned char*)p;flash.assign(b,b+n);return n; }
 void end() {}
};
''')
source = str(root / 'src/runtime_diagnostics.cpp').replace('\\', '/')
(work / 'test.cpp').write_text('''#include <cassert>
#include <iostream>
#include "''' + source + '''"
int main() {
 runtimeDiagnosticsBegin();
 runtimeDiagnosticsMark(23);runtimeDiagnosticsMark(32,true);
 assert(writes==0 && writableOpens==0);
 reason=ESP_RST_PANIC;runtimeDiagnosticsBegin();
 assert(previousValid && previousMain==23 && previousNetwork==32);
 runtimeDiagnosticsCaptureSdFailure();assert(writes==1 && writableOpens==1);
 assert(validFault(storedFault) && storedFault.reset==ESP_RST_PANIC && storedFault.main==23);
 const auto captured=flash;
 for(int i=0;i<1000;++i)runtimeDiagnosticsCaptureSdFailure();
 assert(writes==1);
 // Simulate losing RTC contents and all ordinary RAM while retaining NVS.
 retained.magic=0;reason=ESP_RST_POWERON;runtimeDiagnosticsBegin();
 assert(!previousValid && validFault(storedFault) && storedFault.main==23);
 for(int i=0;i<100;++i){runtimeDiagnosticsMark(10);runtimeDiagnosticsBegin();runtimeDiagnosticsCaptureSdFailure();}
 assert(writes==1 && writableOpens==1 && flash==captured);
 DynamicJsonDocument doc(2048);runtimeDiagnosticsDescribe(doc.to<JsonObject>());
 assert(doc["runtimeDiagnostics"]["sdFault"]["available"].as<bool>());
 assert(doc["runtimeDiagnostics"]["sdFault"]["previousMain"]=="Wi-Fi exit: loading soundfont");
 // Bad records are rejected and can be replaced once at an actual SD fault.
 flash[0]^=1;runtimeDiagnosticsBegin();assert(!validFault(storedFault));
 assert(writes==1);runtimeDiagnosticsCaptureSdFailure();assert(writes==2);
 std::cout<<"Runtime diagnostics passed: no healthy-boot writes, first fault only, power-loss retention, corrupt-record rejection.\\n";
}
''')
compiler = shutil.which('g++')
if not compiler:
    raise SystemExit('g++ is required for diagnostics host tests.')
binary = work / 'test.exe'
subprocess.run([compiler, '-std=c++17', '-I' + str(work), '-I' + str(root / 'include'),
                '-I' + str(root / '.pio/libdeps/main_lightsaber_esp32/ArduinoJson/src'),
                str(work / 'test.cpp'), '-o', str(binary)], check=True)
subprocess.run([str(binary)], check=True)
