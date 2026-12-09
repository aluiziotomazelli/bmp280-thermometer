# Componente `bmp280`

Driver BMP280 próprio, em C++, com:

- Parse dos 24 bytes de calibração.
- Compensação inteira de temperatura (0.01 °C) e pressão (Pa).
- Init/read via `idf_hals::II2cHAL` e `idf_hals::ISysRomHAL`.
- Mock exportável `MockBmp280Sensor` para os componentes de aplicação.

## Build

O componente é registrado automaticamente nos projetos que o declaram em
`REQUIRES` ou `COMPONENTS`.

## Testes

Os testes de host ficam em `host_test/test_thermometer`:

```bash
source /home/german/esp/esp-idf-v6.0.2/export.sh
idf.py -C host_test/test_thermometer build
./host_test/test_thermometer/build/test_thermometer.elf
```

## Golden vector

O vetor do datasheet da Bosch é usado em `test_bmp280_calibration` e
`test_bmp280_compensator`:

- `adc_t = 519888` -> `t_fine = 128422`, `T = 2508` (25.08 °C)
- `adc_p = 415148` -> `p_q24_8 = 25767233`, `p_pa = 100653`

O driver C da Bosch não é incluído no componente; ele pode ser usado apenas
como oráculo de teste, conforme o blueprint.
