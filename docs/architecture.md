# Arquitetura — bmp280-thermometer

## 1. Resumo

Firmware independente para ESP32-C3 com:

- Sensor BMP280 via I2C.
- Display OLED SSD1306 128x64 via I2C.
- Botão mecânico para alternar entre três telas: temperatura, pressão e combinada.
- Histórico rolante de mín/máx (24 h, 7 d, 30 d, 1 ano) persistido em NVS.
- ESP-IDF v6.0.2 em `~/esp/esp-idf-v6.0.2`.
- Sem submódulos: as HALs e o `display_gfx` são copiados para `components/` e mantidos neste repositório.

O objetivo é manter o domínio testável em host, isolar todo acesso a hardware e permitir bring-up incremental.

## 2. Decisões fixadas

| Item | Decisão |
| :--- | :--- |
| Target | ESP32-C3 |
| IDF | v6.0.2 |
| Submódulos | Nenhum. Código copiado para `components/` |
| I2C SDA | GPIO8 |
| I2C SCL | GPIO9 |
| I2C speed | 400 kHz alvo, 100 kHz fallback |
| OLED | SSD1306 128x64, endereço 0x3C, mesmo modelo do smart-farm-hub |
| OLED reset | `rst_gpio = -1` (sem pino de reset dedicado) na v1; reset por comando |
| BMP280 | Endereço configurável: 0x76 (SDO=GND) ou 0x77 (SDO=VDDIO) |
| Driver BMP280 | Próprio em C++; o driver C da Bosch é usado apenas como oráculo de teste |
| Botão | Mecânico, active-low para GND, pull-up interno |
| Botão GPIO | Configurável; default GPIO10 |
| Botão, leitura | Polling com FSM a cada 10-20 ms; sem ISR |
| Touch | Não usar. ESP32-C3 não possui touch nativo |
| Concorrência | Uma tarefa cooperativa de 20 ms; sem task por periférico |
| Amostragem | Configurável via `SamplingConfig`; default 5 s |
| Histórico | Janelas rolantes por período: 24 h (1 min × 1440), 7 d (1 h × 168), 30 d (1 h × 720) e 1 ano (1 dia × 365) |
| Persistência do histórico | NVS incremental, um bucket finalizado por gravação; sem histórico por data |
| Unidades | Temperatura em 0.01 °C (`int32_t`); pressão em Pa (`int32_t`) |
| Float | Inteiro em todo o domínio, histórico, NVS e formatação. Exceção isolada: `PressureReducer` (redução ao nível do mar) pode usar `float` internamente, com fronteira inteira (`int32_t` Pa de entrada/saída) e validação de finitude/faixa antes de converter |
| Erros | `esp_err_t`; sem exceções, sem RTTI |
| Nomenclatura | Classes `PascalCase`; métodos/variáveis `snake_case`; arquivos `snake_case` |

### Atenção de hardware: GPIO8/GPIO9 são strapping pins

No ESP32-C3, GPIO2, GPIO8 e GPIO9 participam do modo de boot. Usar GPIO8/GPIO9 para I2C é possível, mas exige:

- Pull-ups externos no barramento (4.7 kΩ típicos).
- Garantir que OLED e BMP280 não segurem SDA/SCL em nível baixo durante o reset.
- Se houver problema de boot, mover o I2C para GPIO6/GPIO7 ou GPIO4/GPIO5.

## 3. Estrutura do repositório

```text
bmp280-thermometer/
├── CMakeLists.txt
├── sdkconfig.defaults
├── partitions.csv
├── docs/
│   ├── architecture.md
│   ├── bmp280_blueprint.md
│   └── history_blueprint.md
├── components/
│   ├── idf_hals/
│   │   ├── CMakeLists.txt
│   │   ├── README.md
│   │   ├── include/
│   │   │   ├── interfaces/
│   │   │   │   ├── i_hal_gpio.hpp
│   │   │   │   ├── i_hal_i2c.hpp
│   │   │   │   ├── i_hal_timer.hpp
│   │   │   │   ├── i_hal_sys_rom.hpp
│   │   │   │   ├── i_hal_freertos.hpp
│   │   │   │   └── i_hal_nvs.hpp
│   │   │   ├── mocks/
│   │   │   │   ├── mock_hal_gpio.hpp
│   │   │   │   ├── mock_hal_i2c.hpp
│   │   │   │   ├── mock_hal_timer.hpp
│   │   │   │   ├── mock_hal_sys_rom.hpp
│   │   │   │   ├── mock_hal_freertos.hpp
│   │   │   │   └── mock_hal_nvs.hpp
│   │   │   ├── hal_gpio.hpp
│   │   │   ├── hal_i2c.hpp
│   │   │   ├── hal_timer.hpp
│   │   │   ├── hal_sys_rom.hpp
│   │   │   ├── hal_freertos.hpp
│   │   │   └── hal_nvs.hpp
│   │   └── src/
│   │       ├── hal_gpio.cpp
│   │       ├── hal_i2c.cpp
│   │       ├── hal_timer.cpp
│   │       ├── hal_sys_rom.cpp
│   │       ├── hal_freertos.cpp
│   │       └── hal_nvs.cpp
│   ├── bmp280/
│   │   ├── CMakeLists.txt
│   │   ├── README.md
│   │   ├── include/
│   │   │   ├── bmp280_register_map.hpp
│   │   │   ├── bmp280_types.hpp
│   │   │   ├── bmp280_calibration.hpp
│   │   │   ├── bmp280_compensator.hpp
│   │   │   ├── bmp280_sensor.hpp
│   │   │   ├── interfaces/i_bmp280_sensor.hpp
│   │   │   └── mocks/mock_bmp280_sensor.hpp
│   │   ├── src/
│   │   │   ├── bmp280_calibration.cpp
│   │   │   ├── bmp280_compensator.cpp
│   │   │   └── bmp280_sensor.cpp
│   │   └── test_apps/
│   │       └── test_build/
│   │           ├── CMakeLists.txt
│   │           ├── sdkconfig.defaults
│   │           └── main/
│   │               ├── CMakeLists.txt
│   │               └── main.cpp
│   ├── display_gfx/             # copiado do smart-farm-hub e portado para IDF 6.0.2
│   ├── button_input/
│   │   ├── include/
│   │   │   ├── button_event.hpp
│   │   │   ├── button_config.hpp
│   │   │   ├── button_click_detector.hpp
│   │   │   ├── gpio_button_input.hpp
│   │   │   ├── interfaces/i_button_input.hpp
│   │   │   └── mocks/mock_button_input.hpp
│   │   └── src/
│   ├── thermometer_ui/
│   │   ├── include/
│   │   │   ├── screen_mode.hpp
│   │   │   ├── screen_mode_cycler.hpp
│   │   │   ├── measurement_view.hpp
│   │   │   ├── measurement_formatter.hpp
│   │   │   ├── screen_presenter.hpp
│   │   │   ├── ui_controller.hpp
│   │   │   ├── interfaces/i_screen_renderer.hpp
│   │   │   ├── screens/temperature_screen_renderer.hpp
│   │   │   ├── screens/pressure_screen_renderer.hpp
│   │   │   ├── screens/combined_screen_renderer.hpp
│   │   │   └── mocks/mock_screen_renderer.hpp
│   │   └── src/
│   └── thermometer_app/
│       ├── include/
│       │   ├── thermometer_app.hpp
│       │   ├── sampling_config.hpp
│       │   ├── history_types.hpp
│       │   ├── rolling_extremes.hpp
│       │   ├── history_aggregator.hpp
│       │   ├── nvs_history_store.hpp
│       │   ├── interfaces/i_history_store.hpp
│       │   └── mocks/mock_history_store.hpp
│       └── src/
│           ├── history_aggregator.cpp
│           └── nvs_history_store.cpp
├── host_test/
│   ├── CMakeLists.txt
│   ├── coverage_common.cmake
│   ├── gtest/
│   └── test_thermometer/
│       ├── CMakeLists.txt
│       ├── sdkconfig.defaults
│       └── main/
│           ├── main.cpp
│           ├── test_hal_*.cpp
│           ├── test_bmp280_*.cpp
│           └── test_*.cpp
└── main/
    ├── CMakeLists.txt
    ├── main.cpp
    ├── composition_root.hpp
    └── composition_root.cpp
```

`components/bmp280/test_apps/test_build/` é o único `test_apps/` do repositório: valida compilação e link do componente no target ESP32-C3. O app final continua na raiz (`main/`); ainda não há `integration_public`.

## 4. Componentes e responsabilidades

| Componente | Responsabilidade | Depende de |
| :--- | :--- | :--- |
| `idf_hals` | Interfaces, implementações e mocks de GPIO, I2C, timer, SysRom, FreeRTOS e NVS | IDF |
| `display_gfx` | Driver SSD1306, framebuffer, fontes e `IGraphicsContext` | `esp_lcd` (não-Linux) |
| `bmp280` | Calibração, compensação inteira, init/read via I2C; Bosch apenas como oráculo de teste | `idf_hals` |
| `button_input` | FSM pura de debounce/clique e adaptador GPIO; polling | `idf_hals` |
| `thermometer_ui` | Modos, formatação, renderização e controle de UI | `display_gfx` |
| `thermometer_app` | Orquestração da tarefa, cadência, histórico por período e persistência NVS | `bmp280`, `button_input`, `thermometer_ui`, `idf_hals` |
| `main` | Composition root e `app_main` | todos os componentes concretos |

### Classes principais

| Classe | Responsabilidade | Linhas estimadas |
| :--- | :--- | :--- |
| `Bmp280Calibration` | Parse dos 24 bytes de calibração | ~80 |
| `Bmp280Compensator` | Compensação inteira T (0.01 °C) e P (Q24.8 → Pa) | ~130 |
| `Bmp280Sensor` | Chip ID, reset, calibração, config e leitura via `II2cHAL` | ~200 |
| `ButtonClickDetector` | FSM pura de debounce e clique | ~120 |
| `GpioButtonInput` | Adaptador `IGpioHAL` + `ITimerHAL` | ~100 |
| `ScreenModeCycler` | Ciclo entre três modos | ~50 |
| `MeasurementFormatter` | Formatação sem `float` | ~120 |
| `TemperatureScreenRenderer` | Layout de temperatura | ~65 |
| `PressureScreenRenderer` | Layout de pressão | ~65 |
| `CombinedScreenRenderer` | Layout combinado | ~95 |
| `ScreenPresenter` | Seleciona renderer e faz flush | ~90 |
| `UiController` | Modo, cadência e dirty flag | ~150 |
| `RollingExtremes<N>` | Ring fixo de buckets com mín/máx e detecção de gap | ~180 |
| `HistoryAggregator` | Compõe anéis de 24 h, 30 d e 1 ano e expõe períodos | ~150 |
| `NvsHistoryStore` | Persiste buckets finalizados e recordes via `IHalNvs` | ~150 |
| `HalNvs` | Wrapper de `nvs_flash`/`nvs` para a partição de histórico | ~100 |
| `ThermometerApp` | Tarefa periódica e orquestração | ~220 |
| `CompositionRoot` | Montagem das dependências | ~160 |

## 5. HAL local e portabilidade para IDF v6.0.2

### 5.1 Subconjunto copiado

Status: o subconjunto original foi portado do `smart-farm-hub/components/idf_hals` para `components/idf_hals` e validado no host (Linux) e no target (ESP32-C3). O HAL de NVS, o `NvsHistoryStore` e a integração de amostragem/histórico/UI/botão/display no `ThermometerApp`/`CompositionRoot` têm implementação e testes de host; resta o bring-up/validação em hardware real.

Itens presentes:

- `i_hal_gpio.hpp` e `hal_gpio.*`
- `i_hal_i2c.hpp` e `hal_i2c.*`
- `i_hal_timer.hpp` e `hal_timer.*`
- `i_hal_sys_rom.hpp` e `hal_sys_rom.*`
- `i_hal_freertos.hpp` e `hal_freertos.*`
- Mocks correspondentes

HAL de NVS:

- `i_hal_nvs.hpp`, `mock_hal_nvs.hpp` e `hal_nvs.*` (o `hal_nvs.cpp` compila apenas no target; o host usa `MockHalNvs`)

Não copiados: touch, ADC, PCNT, SNTP, sleep, system time. O NVS entra apenas como HAL de armazenamento do histórico; não há histórico por data nem dependência de relógio de parede.

### 5.2 Adaptações aplicadas no v6.0.2

| Problema | Adaptação aplicada |
| :--- | :--- |
| Componente `driver` é legado e retorna cedo no Linux | Não depender de `driver`. Usar `esp_driver_gpio`, `esp_driver_i2c`, `esp_timer`, `esp_rom` |
| `i_hal_gpio.hpp` incluía `driver/gpio.h` | Interface usa tipos simples (`int` para pino, `bool` para pull-up/pull-down) |
| `hal_gpio.cpp` incluía `driver/gpio.h` | Compila apenas em target não-Linux; no Linux, testes usam `MockGpioHAL` |
| `i_hal_i2c.hpp` dependia de `driver/i2c_master.h` | `__has_include` e fallback de typedefs para Linux |
| `i_hal_freertos.hpp` incluía headers FreeRTOS | Host tests rodam no target Linux do ESP-IDF, não em CMake puro |
| `esp_lcd` não é construído no Linux | No host, `HalDisplaySsd1306` usa o caminho dummy existente |
| `display_gfx` requeria `driver` | Trocar por `esp_lcd` (e, se necessário, `esp_driver_gpio` e `esp_driver_i2c`) |
| Designated initializers em C++ | Substituir por atribuições simples |
| `esp_lcd` no C3 | Verificar no build do target as dependências `esp_hal_lcd`, `esp_driver_spi` e `esp_driver_parlio` |

### 5.3 Interfaces mínimas

| Interface | Métodos |
| :--- | :--- |
| `IGpioHAL` | `config_input(int pin, bool pull_up, bool pull_down)`, `get_level(int pin)`, `reset_pin(int pin)` |
| `II2cHAL` | `new_master_bus`, `master_bus_add_device`, `master_transmit`, `master_transmit_receive`, `master_probe`, `master_bus_reset`, `del_master_bus`, `master_bus_rm_device` |
| `ITimerHAL` | `get_time_us()` |
| `ISysRomHAL` | `delay_us(uint32_t)` |
| `IHalFreertos` | `task_create`, `task_delay`, `task_delete`, `task_get_stack_high_water_mark` |
| `IHalNvs` | `init_partition`, `read_blob`, `write_blob`, `erase_key`, `erase_namespace`, `for_each` |

Todas as interfaces usam `esp_err_t` e tipos simples. Nenhum header de hardware entra no domínio.

## 6. Fluxo de execução

```mermaid
flowchart LR
    BTN[Botão mecânico] --> GPIO[GpioButtonInput]
    GPIO --> APP[ThermometerApp]
    BMP[BMP280] --> SENSOR[Bmp280Sensor]
    SENSOR --> APP
    APP --> HIST[HistoryAggregator]
    HIST --> STORE[NvsHistoryStore]
    STORE --> NVS[(NVS)]
    APP --> CTRL[UiController]
    CTRL --> PRES[ScreenPresenter]
    PRES --> GFX[FramebufferGraphicsContext]
    GFX --> OLED[SSD1306]
```

Ciclo da tarefa cooperativa (20 ms):

1. Ler o botão com a FSM (`IButtonInput::poll(now_ms)`).
2. Em `SHORT_PRESS`, avançar o modo e marcar dirty.
3. Quando `now_ms - last_sample_ms >= sample_period_ms` (default 5 s), ler o BMP280 e atualizar o histórico (pressão de estação). Leituras I2C inválidas/corrompidas são rejeitadas pelo `Bmp280Sensor` (sentinel `0x80000` e faixa plausível).
4. Atualizar `MeasurementView` com validade separada: temperatura sempre que houver amostra válida; pressão de exibição (nível do mar) apenas quando a conversão via `PressureReducer` for válida. Histórico/NVS permanece em pressão de estação.
5. Agregar a amostra nos anéis de 1 min, 1 h e 1 dia do `HistoryAggregator`.
6. Ao finalizar um bucket, persistir apenas esse bucket via `IHistoryStore` (NVS).
7. Se dirty e respeitado o intervalo mínimo, renderizar e fazer flush.
8. `task_delay(20 ms)`.

O `ThermometerApp` é o único dono do I2C, do GPIO e do display. Não há mutex na v1.

## 7. Contratos principais

| Contrato | Semântica |
| :--- | :--- |
| `IBmp280Sensor::init()` | Lê chip ID, faz soft reset, lê calibração e configura o sensor |
| `IBmp280Sensor::read(Bmp280Sample&)` | Lê 6 bytes de dados, compensa e rejeita leitura inválida/sentinel (`ESP_ERR_INVALID_RESPONSE`); não sobrescreve `out` em erro |
| `Bmp280Sample` | `temperature_centi_c` (`int32_t`) e `pressure_pa` (`int32_t`) |
| `Bmp280Config` | Endereço, oversampling, filtro, standby e modo; default 0x76, normal |
| `SamplingConfig` | `sample_period_ms` (default 5000) |
| `HistoryPeriod` | `LAST_24_H`, `LAST_7_D`, `LAST_30_D`, `LAST_365_D`; janelas rolantes, sem data |
| `HistoryAggregator::add(sample, now_us)` | Atualiza os anéis de minuto, hora e dia e finaliza buckets |
| `HistoryAggregator::extremes(period, out)` | Mín/máx do período por varredura do anel correspondente |
| `HistoryAggregator::resume_after_restore()` | Fixa o time base após o boot a partir do maior índice persistido |
| `IHistoryStore::save_bucket(ring, slot, bucket)` | Persiste um bucket finalizado na NVS |
| `IHistoryStore::save_all_time(extremes)` | Persiste os recordes all-time quando mudam |
| `NvsHistoryStore::load(HistoryAggregator&)` | Restaura os anéis e os recordes all-time no boot |
| `IHalNvs` | Acesso a partição/namespace NVS; usado apenas pelo `NvsHistoryStore` |
| `IButtonInput::poll(now_ms)` | Retorna `NONE`, `SHORT_PRESS` ou `LONG_PRESS` |
| `ScreenMode` | `TEMPERATURE`, `PRESSURE`, `COMBINED` |
| `MeasurementView` | `temperature_valid`, `temperature_centi_c`, `pressure_valid`, `sea_level_pressure_pa` (pressão de exibição em nível do mar) |
| `MeasurementFormatter` | Formata °C e hPa sem `float` |
| `IScreenRenderer::render(view, gfx)` | Desenha o layout do modo |
| `ScreenPresenter::present(mode, view)` | Limpa, seleciona renderer e faz flush |
| `UiController` | Controla modo, cadência e dirty flag |
| `ThermometerApp::run_once(now_ms)` | Um passo testável do loop |

## 8. Estratégia de testes

| Tipo | Como executar | Cobertura |
| :--- | :--- | :--- |
| Lógica pura | `idf.py -C host_test/test_thermometer build` | Calibração, compensação, formatação, FSM do botão, ciclagem de modos |
| Sensor BMP280 | Target Linux + `MockI2cHAL` + `MockSysRomHAL` | Init, chip ID, NACK, calibração, leitura de 6 bytes, rejeição de sentinel/faixa inválida |
| Oráculo Bosch (opcional) | Host test com `bmp280.c` e barramento falso | Diferencial da compensação inteira |
| Renderização | Target Linux + `FramebufferGraphicsContext` + `HalDisplaySsd1306` dummy | Inspeção de `get_buffer()` para textos, linhas e posições |
| App | Target Linux + mocks de sensor, botão, timer e FreeRTOS | Cadência, troca de modo, dirty flag, estado inválido |
| Histórico puro | Target Linux + `gtest` | Rollover, gaps, períodos, `sizeof(HistoryBucket)` |
| Persistência | Target Linux + `MockHalNvs` | Round-trip, schema, chave corrompida, restauração no boot |
| On-target | Build da raiz (`idf.py build`) e `components/bmp280/test_apps/test_build` | Compilação e link do app e do componente |
| Integração | `test_apps/integration_public` (futuro) | Bring-up real, gravação/restauração NVS e power-cycle |

Testes de host usam o modelo do `battery_monitor`: projeto ESP-IDF com target Linux e `gtest`, centralizado em `host_test/test_thermometer`.

## 9. Ordem de implementação

1. [feito] Criar o projeto ESP-IDF v6.0.2 para `esp32c3`.
2. [feito] Portar o subconjunto de HAL para `components/idf_hals` e adaptar ao v6.0.2.
3. [feito] Criar os mocks e validar o build Linux e o build target.
4. [feito] Implementar `bmp280` puro e I2C com TDD, conforme `docs/bmp280_blueprint.md`.
5. [feito] Adicionar `components/bmp280/test_apps/test_build` para validar o link do componente no target.
6. [feito] Portar `display_gfx` para `components/display_gfx` e ajustar o CMake.
7. [feito] Validar os host tests existentes do `display_gfx` no v6.0.2.
8. [feito] Implementar `button_input` com TDD (polling, sem ISR, `poll(now_ms)`).
9. [feito] Implementar `thermometer_ui` com TDD (domínio + render/presenter/controller).
10. [feito] Adicionar `IHalNvs`/`HalNvs` e a partição NVS do histórico.
11. [feito] Implementar `thermometer_app` com TDD, incluindo `RollingExtremes`, `HistoryAggregator` (24 h/7 d/30 d/1 ano) e `NvsHistoryStore`.
12. [feito] Integrar `main`, `CompositionRoot` e `app_main` (sensor + histórico + UI + botão + display + reducer).
13. [feito] Validar build host e build target (ESP32-C3) do app integrado.
14. [pendente] Fazer o bring-up com hardware real.

## 10. Riscos e atenções

| Risco | Mitigação |
| :--- | :--- |
| GPIO8/GPIO9 são strapping pins | Pull-ups externos e teste de boot; fallback para GPIO6/GPIO7 |
| `esp_lcd` no C3 | Validar no build do target; se falhar, isolar o painel I2C ou usar driver mínimo próprio |
| `std::vector` no framebuffer | Uma alocação de ~1 KB no init; aceitável na v1. Trocar por buffer estático se necessário |
| Designated initializers | Usar atribuições campo a campo no `display_gfx` |
| Endereço do BMP280 desconhecido | Default 0x76 e scan I2C no bring-up |
| Chip ID do BMP280 | Aceitar 0x56/0x57/0x58; rejeitar 0x60 (BME280) |
| OLED sem pino de reset | `rst_gpio = -1`; o driver usa reset por comando |
| Latência do botão | FSM local com debounce de 20 ms, polling de 10-20 ms, sem double-click na v1 |
| Stack da tarefa | 4096 bytes; monitorar `task_get_stack_high_water_mark` (retorna bytes) |
| Memória do histórico | Buckets compactos: 24 h + 30 d + 1 ano ≈ 30 KiB; nunca amostras cruas |
| Desgaste da NVS | Persistir um bucket finalizado por gravação; não regravar o anel inteiro; partição dedicada ≥256 KiB |
| Queda de energia | Perde no máximo o bucket corrente (≤1 min); buckets finalizados já estão na NVS |
| Leitura inválida/sentinel do BMP280 | Implementado: `Bmp280Sensor` rejeita ADC bruto `0x80000` (temperatura/pressão) e faixa plausível (-40,00..85,00 °C, 300..1100 hPa) antes de expor a amostra; `ThermometerApp` descarta erro e não atualiza UI/histórico. |
| Tempo desligado | Sem RTC/SNTP, as janelas são "últimos N buckets gravados"; o intervalo desligado não entra |
| VDDIO do BMP280 desligado com I2C em alto | Nunca desenergizar com pull-ups ativos; usar soft reset (ver seção 12) |
| OLED alimentado por GPIO | Corrente típica 12-20 mA e pico ~27 mA; usar load switch, não GPIO direto (ver seção 12) |
| Barramento I2C compartilhado | O driver `i2c_master` do IDF serializa transações por barramento; não criar/remover devices em runtime |

## 11. Próximos passos

1. [feito] Implementar `bmp280` conforme `docs/bmp280_blueprint.md`.
2. [feito] Validar o link do componente no target com `components/bmp280/test_apps/test_build`.
3. [feito] Portar `display_gfx` e validar os host tests no v6.0.2.
4. [feito] Implementar `button_input` com polling e FSM.
5. [feito] Implementar `thermometer_ui` (modos, formatação inteira, renderers, presenter/controller).
6. [feito] Implementar o histórico por período (`docs/history_blueprint.md`).
7. [feito] Adicionar `IHalNvs`/`HalNvs`, partição de 256 KiB e `NvsHistoryStore`.
8. [feito] Implementar `thermometer_app` com `SamplingConfig` e integração do histórico.
9. [feito] Integrar `CompositionRoot` e `app_main` (sensor + histórico + UI + botão + display + reducer).
10. [pendente] Bring-up real no hardware: validar GPIO8/9, endereços I2C (0x76/0x77, 0x3C), power-cycle completo e medir consumo/stack.

## 12. Consumo e energização dos módulos

### 12.1 Consumo de referência

| Item | Condição | Consumo | Fonte |
| :--- | :--- | :--- | :--- |
| BMP280 (die) | 1 Hz forced, ultra-low power (×1/×1) | 2.74 µA typ / 4.16 µA max | Datasheet Bosch |
| BMP280 (die) | 1 Hz forced, ultra-high resolution (×16/×2) | 24.8 µA typ / 36.85 µA max | Datasheet Bosch |
| BMP280 (die) | Pico durante medição | 720 µA typ / 1120 µA max | Datasheet Bosch |
| BMP280 (die) | Sleep | 0.1 µA typ / 0.3 µA max | Datasheet Bosch |
| Módulo GY-BMP280-3.3 | 3.3 V, pico | ~1.12 mA | Components101 |
| SSD1306 128×64 (módulo) | 3.3 V, 50% dos pixels | 15.0 mA typ / 23.0 mA max | Winstar |
| SSD1306 128×64 (módulo) | 3.3 V, tela toda branca | ~24 mA (I2C) a ~27 mA (SPI) | DFRobot |
| SSD1306 128×64 (módulo) | Display off | ~2 mA | DFRobot |

Observações:

- O BMP280 é desprezível no orçamento: mesmo em alta resolução fica na casa de dezenas de µA.
- O OLED domina: ~15-25 mA típico, com picos de ~27 mA. O módulo inclui controlador e charge pump.
- Módulos BMP280 com regulador e level shifter (variantes 5 V) podem acrescentar corrente de quiescência e vazamento nos level shifters. Medir o módulo real no bring-up.
- Para um device alimentado pela rede, o consumo não é restrição; a preocupação é térmica/reset, não bateria.

### 12.2 Limites de GPIO do ESP32-C3

| Parâmetro | Valor |
| :--- | :--- |
| Corrente de source por pino (drive 3, 3.3 V) | 40 mA typ |
| Corrente de sink por pino (drive 3, 3.3 V) | 28 mA typ |
| Drive default | 20 mA; GPIO2-5: 10 mA; GPIO18/19: 40 mA |
| Corrente cumulativa de IO (absoluta) | 1000 mA |

Alimentar o OLED diretamente por um GPIO é **marginal e não recomendado**:

- O consumo típico de 15-25 mA já encosta no drive default de 20 mA.
- O pico/inrush do charge pump pode exceder o limite do pino.
- O nível alto do GPIO pode cair sob carga, reduzindo a margem do regulador/controlador.

### 12.3 Recomendação de energização

1. Usar módulos 3.3 V no trilho 3.3 V comum (GY-BMP280-3.3 e OLED 3.3 V). Evita LDO e level shifter desnecessários.
2. Manter o BMP280 sempre energizado. O reset previsto é por software (`0xE0 = 0xB6`); o sensor não tem pino de reset.
3. Manter o OLED sempre energizado e resetar por comando/sequência de init. Se o módulo expuser o pino RES, usá-lo; se não, reset por software.
4. Se hard reset for realmente necessário, usar um **load switch** (P-MOSFET ou CI) em vez de GPIO direto:
   - P-MOSFET high-side (ex.: AO3401) com pull-up no gate e GPIO controlando via N-MOSFET/NPN.
   - Pull-down no trilho comutado para descarregar quando desligado.
   - Capacitor de bulk (10-100 µF) para absorver o inrush do OLED.
   - Controlar por GPIO não-strapping (ex.: GPIO3/4/5), evitando GPIO2/8/9 (strapping), GPIO10 (botão), GPIO20/21 (UART) e GPIO18/19 (USB).
5. **Nunca desligar o BMP280 com SDA/SCL em nível alto.** O datasheet alerta que manter pinos de interface em alto com VDDIO desligado pode danificar o device por corrente nos diodos ESD. Se houver power gating, os pull-ups de I2C devem estar no trilho comutado ou desabilitados antes de desligar.
6. Para economizar energia sem power gating, usar o comando de display off do SSD1306 (`0xAE`); o módulo cai para ~2 mA e evita back-powering.
7. Medir o consumo real do módulo no bring-up (multímetro ou INA219) antes de decidir por load switch.

### 12.4 Fontes

- Bosch BMP280 datasheet: <https://www.bosch-sensortec.com/media/boschsensortec/downloads/datasheets/bst-bmp280-ds001.pdf>
- Módulo GY-BMP280-3.3: <https://components101.com/sensors/gy-bmp280-module>
- OLED SSD1306 128×64 (Winstar): <https://www.winstar.com.tw/zh-cn/products/oled-module/graphic-oled-display/dual-color-oled.html>
- OLED 0.96" DFRobot: <https://www.dfrobot.com/product-2017.html>
- ESP32-C3 datasheet: <https://documentation.espressif.com/esp32-c3_datasheet_en.pdf>
