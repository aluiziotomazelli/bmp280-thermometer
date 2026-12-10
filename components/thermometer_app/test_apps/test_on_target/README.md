# History On-Target Test (no BMP280)

Unity test app for `thermometer_app` history persistence on ESP32-C3. It does not use the BMP280 sensor; samples are injected directly into `HistoryAggregator`.

## What it validates

- `History NVS round-trip in same boot`: writes finalized buckets/all-time to NVS and reloads in the same boot.
- `History NVS seed for reboot or power-cycle`: clears history and stores a known dataset.
- `History NVS restore after reboot or power-cycle`: reads the dataset after reset/power-cycle and checks bucket continuity.

## Run

```bash
source $HOME/esp/esp-idf-v6.0.2/export.sh
cd components/thermometer_app/test_apps/test_on_target
idf.py set-target esp32c3
idf.py build flash monitor
```

In the Unity menu:

1. Run `[history][nvs]`.
2. Run `[history][seed]`.
3. Reset the board (software reset) and run `[history][restore]`.
4. For real power-cycle validation, run `[history][seed]`, power the board off/on, then run `[history][restore]`.
