# Root Target Build Test

Minimal ESP32-C3 target build app that instantiates the project's public classes (HALs, BMP280, history/NVS, pressure reducer, thermometer app, and exportable mocks).

Purpose:
- validate target compilation/linking of integrated components;
- generate `build/compile_commands.json` for clangd/IDE symbol indexing.

## Build

```bash
source $HOME/esp/esp-idf-v6.0.2/export.sh
cd test_apps/test_build
idf.py set-target esp32c3
idf.py build
```
