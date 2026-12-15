# bmp280-thermometer

[![Host Tests](https://github.com/aluiziotomazelli/bmp280-thermometer/actions/workflows/host_test.yml/badge.svg)](https://github.com/aluiziotomazelli/bmp280-thermometer/actions/workflows/host_test.yml)
[![ESP-IDF Build](https://github.com/aluiziotomazelli/bmp280-thermometer/actions/workflows/build.yml/badge.svg)](https://github.com/aluiziotomazelli/bmp280-thermometer/actions/workflows/build.yml)
[![Coverage](https://img.shields.io/badge/coverage-report-blue)](https://aluiziotomazelli.github.io/bmp280-thermometer/index.html)

## Instant thermometer / barometer with rolling history

**Target:** ESP32‑C3  
**IDF:** v6.0.2  
**Sensors:** BMP280 (temperature 0.01 °C, pressure Pa via I²C)  
**Display (planned):** SSD1306 128×64 (I²C, address 0x3C)  
**User input:** Mechanical button (GPIO10)  
**History:** Rolling windows – 24 h (1 min × 1440), 7 d (1 h × 168), 30 d (1 h × 720), 1 y (1 d × 365) – persisted in a dedicated NVS partition (`hist`, 256 KiB).  
**No float, no RTTI, no exceptions** – all errors returned as `esp_err_t`.

### Quick start (host tests)
```bash
source ~/esp/esp-idf-v6.0.2/export.sh
idf.py -C host_test/test_thermometer build
./host_test/test_thermometer/build/test_thermometer.elf
```

### Quick start (target ESP32‑C3)
```bash
source ~/esp/esp-idf-v6.0.2/export.sh
idf.py build
idf.py flash
idf.py monitor
```

### Repository structure
- `components/idf_hals` – HALs for GPIO, I2C, timer, SysRom, FreeRTOS, NVS (plus mocks).
- `components/bmp280` – Own C++ driver (calibration, full compensation, I²C via `II2cHAL`).
- `components/thermometer_app` – `RollingExtremes`, `HistoryAggregator`, `NvsHistoryStore`, `ThermometerApp`, `SamplingConfig`.
- `main/` – `CompositionRoot` + `app_main` (NVS, I²C, sensor init and a cooperative task with a 20 ms loop).
- `host_test/test_thermometer/` – ESP‑IDF Linux project with gtest (calibration, compensation, sensor with mocks, rolling extremes, aggregator, NVS, app).
- `partitions.csv` – custom 4 MB partition table with the `hist` partition.
- `docs/` – `architecture.md`, `bmp280_blueprint.md`, `history_blueprint.md`.

### Useful commands
- `idf.py -C host_test/test_thermometer build && ./host_test/test_thermometer/build/test_thermometer.elf`
- `find ... -name '*.gcda' -delete` (clear coverage files before running host)
- `clang-format --dry-run --Werror <files>` (style: Allman for types/functions, control‑statement braces on the same line, indent 4, column 120, `SortIncludes: false`).
- `idf.py build` (target), `idf.py erase-flash`, `esptool.py ... erase_region 0x310000 0x40000` (erase only `hist` if needed).

### Current status (integration)
- **Completed:** BMP280 driver + host tests, `RollingExtremes`, `HistoryAggregator`, `IHalNvs`/`HalNvs`, `MockHalNvs`, `NvsHistoryStore`, `hist` partition, 69 host tests passing, target build OK.
- **In progress:** `ThermometerApp` + `CompositionRoot` now sample and persist history (20 ms task, no UI/display yet).
- **Pending:** `display_gfx`, `button_input`, `thermometer_ui`, complete app integration with OLED and button, hardware bring‑up, target power‑cycle test.

### Code conventions
- C++ with ESP‑IDF v6.0.2, no exceptions/RTTI, `esp_err_t` for errors, `PascalCase` classes, `snake_case` methods/variables, `snake_case` filenames.
- No hardware headers in domain (`history`, `thermometer_app`); use interfaces (`II2cHAL`, `IGpioHAL`, `ITimerHAL`, `IHalNvs`).
- `HistoryAggregator` (~30 KiB) never on the task stack; placed in `CompositionRoot` (static/global).

### License / contribution (optional, generic)
MIT – see `LICENSE` if present.