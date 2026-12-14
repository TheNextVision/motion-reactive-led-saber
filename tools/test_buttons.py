"""Run the real button handler with a deterministic clock and physical GPIO stub."""
from pathlib import Path
import shutil
import subprocess

root = Path(__file__).resolve().parents[1]
work = root / ".pio/host-tests/button-stubs"
work.mkdir(parents=True, exist_ok=True)
headers = {
    "config.h": """#pragma once
#include <cstdint>
#define HIGH 1
#define LOW 0
#define Btn_PIN 33
unsigned long millis();
int digitalRead(int);
struct TestConfig { struct { uint32_t short_press=500, medium_press=1500, long_press=1600; } buttons;
 struct { bool blaster_deflect=true; } effects; };
extern TestConfig cfg;
extern bool outputSerial;
struct TestSerial { template<class T> void print(T){} template<class T> void println(T){} };
extern TestSerial Serial;
""",
    "freertos/FreeRTOS.h": "#pragma once\nusing portMUX_TYPE=int;\n#define portENTER_CRITICAL(x)\n#define portEXIT_CRITICAL(x)\n",
    "freertos/task.h": "#pragma once\n",
    "system.h": "#pragma once\nvoid turnSaberOn();\nvoid turnSaberOff();\nvoid turnSystemOff(bool=true);\n",
    "sdcard.h": "#pragma once\n",
    "mixer_control.h": "#pragma once\n",
    "blaster.h": "#pragma once\nvoid handleBlaster();\n",
    "imu.h": "#pragma once\nstruct TestImu { float accel_y_mps2(){return 1;} };\nextern TestImu imu;\n",
    "lockup_tipdrag.h": "#pragma once\nvoid startLockup();\nvoid startTipDrag();\nvoid stopLockupTipDrag();\n",
    "app_ota.h": "#pragma once\nbool appOtaActive();\n",
    "blade_control.h": "#pragma once\nenum BladeState { BLADE_OFF, BLADE_TURNING_ON, BLADE_ON, BLADE_TURNING_OFF };\nBladeState getBladeState();\n",
}
for name, source in headers.items():
    path = work / name
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(source)
compiler = shutil.which("g++")
if not compiler:
    raise SystemExit("g++ fehlt im PATH.")
exe = work.parent / "test_buttons.exe"
subprocess.run([compiler, "-std=c++11", "-I"+str(work), "-I"+str(root/"include"),
    str(root/"test/host/test_buttons.cpp"), str(root/"src/button_actions.cpp"), "-o", str(exe)], check=True)
subprocess.run([str(exe)], check=True)
