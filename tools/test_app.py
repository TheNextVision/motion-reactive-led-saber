"""Compile and run the real profile store against an in-memory SD adapter."""
from pathlib import Path
import shutil
import subprocess

ROOT = Path(__file__).resolve().parents[1]
compiler = shutil.which("g++")
if not compiler:
    raise SystemExit("g++ fehlt im PATH. Ein C++11-Compiler wird für die Hosttests benötigt.")
output = ROOT / ".pio/host-tests/test_app.exe"
output.parent.mkdir(parents=True, exist_ok=True)
subprocess.run([
    compiler, "-std=c++11", "-DARDUINOJSON_ENABLE_ARDUINO_STRING=1",
    "-DARDUINOJSON_ENABLE_ARDUINO_STREAM=0", "-DARDUINOJSON_ENABLE_ARDUINO_PRINT=0",
    "-I" + str(ROOT / "test/host/stubs"), "-I" + str(ROOT / "include"),
    "-I" + str(ROOT / ".pio/libdeps/main_lightsaber_esp32/ArduinoJson/src"),
    str(ROOT / "test/host/test_app.cpp"), str(ROOT / "src/app_profiles.cpp"), "-o", str(output)
], check=True)
subprocess.run([str(output)], check=True)
