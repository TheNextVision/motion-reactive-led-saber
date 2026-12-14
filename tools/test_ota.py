"""Exercise the real OTA controller with in-memory queue/network/ArduinoOTA adapters."""
from pathlib import Path
import shutil
import subprocess

root = Path(__file__).resolve().parents[1]
compiler = shutil.which("g++")
if not compiler:
    raise SystemExit("g++ fehlt im PATH.")
output = root / ".pio/host-tests/test_ota.exe"
output.parent.mkdir(parents=True, exist_ok=True)
subprocess.run([compiler, "-std=c++11", "-DARDUINOJSON_ENABLE_ARDUINO_STRING=1",
    "-DARDUINOJSON_ENABLE_ARDUINO_STREAM=0", "-DARDUINOJSON_ENABLE_ARDUINO_PRINT=0",
    "-I"+str(root/"test/host/ota_stubs"), "-I"+str(root/"test/host/stubs"),
    "-I"+str(root/"include"), "-I"+str(root/".pio/libdeps/main_lightsaber_esp32/ArduinoJson/src"),
    str(root/"test/host/test_ota.cpp"), str(root/"src/app_ota.cpp"), "-o",str(output)],check=True)
subprocess.run([str(output)],check=True)
