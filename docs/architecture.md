# Arquitetura Inicial — bmp-280-thermometer

## 1. Resumo

Firmware independente para ESP32-C3 com:

- Sensor BMP280 via I2C.
- Display OLED SSD1306 128x64 via I2C.
- Botão mecânico para alternar entre três telas: temperatura, pressão e combinada.
- ESP-IDF v6.0.2 em `/home/german/esp/esp-idf-v6.0.2`.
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
| OLED reset | `rst_gpio = -1` (sem pino de reset dedicado) |
| BMP280 | Endereço configurável: 0x76 (SDO=GND) ou 0x77 (SDO=VDDIO) |
| Botão | Mecânico, active-low para GND, pull-up interno |
| Botão GPIO | Configurável; default GPIO10 |
| Touch | Não usar. ESP32-C3 não possui touch nativo |
| Concorrência | Uma tarefa de dispositivo com tick de 20 ms |
| Amostragem | 1 Hz |
| Unidades | Temperatura em 0.01 °C; pressão em Pa |
| Erros | `esp_err_t`; sem exceções, sem RTTI |
| Nomenclatura | Classes `PascalCase`; métodos/variáveis `snake_case`; arquivos `snake_case` |

### Atenção de hardware: GPIO8/GPIO9 são strapping pins

No ESP32-C3, GPIO8 e GPIO9 participam do modo de boot. Usar os dois para I2C é possível, mas exige:

- Pull-ups externos no barramento (4.7 kΩ típicos).
- Garantir que OLED e BMP280 não segurem SDA/SCL em nível baixo durante o reset.
- Se houver problema de boot, mover o I2C para GPIO6/GPIO7 ou GPIO4/GPIO5.

## 3. Estrutura do repositório

```text
bmp-280-thermometer/
├── CMakeLists.txt
├── sdkconfig.defaults
├── docs/
│   └── architecture.md
├── components/
│   ├── hal/                     # HAL local, subconjunto portado para IDF 6.0.2
│   │   ├── CMakeLists.txt
│   │   ├── include/
│   │   │   ├── interfaces/
│   │   │   │   ├── i_hal_gpio.hpp
│   │   │   │   ├── i_hal_i2c.hpp
│   │   │   │   ├── i_hal_timer.hpp
│   │   │   │   ├── i_hal_sys_rom.hpp
│   │   │   │   └── i_hal_freertos.hpp
│   │   │   ├── hal_gpio.hpp
│   │   │   ├── hal_i2c.hpp
│   │   │   ├── hal_timer.hpp
│   │   │   ├── hal_sys_rom.hpp
│   │   │   ├── hal_freertos.hpp
│   │   │   └── mocks/
│   │   │       ├── mock_hal_gpio.hpp
│   │   │       ├── mock_hal_i2c.hpp
│   │   │       ├── mock_hal_timer.hpp
│   │   │       ├── mock_hal_sys_rom.hpp
│   │   │       └── mock_hal_freertos.hpp
│   │   ├── src/
│   │   │   ├── hal_gpio.cpp
│   │   │   ├── hal_i2c.cpp
│   │   │   ├── hal_timer.cpp
│   │   │   ├── hal_sys_rom.cpp
│   │   │   └── hal_freertos.cpp
│   │   └── host_test/test_hal/
│   ├── display_gfx/             # copiado do smart-farm-hub e portado para IDF 6.0.2
│   │   ├── CMakeLists.txt
│   │   ├── include/
│   │   ├── src/
│   │   ├── host_test/
│   │   └── test_apps/test_build/
│   ├── bmp280/
│   │   ├── CMakeLists.txt
│   │   ├── include/
│   │   │   ├── bmp280_sensor.hpp
│   │   │   ├── bmp280_types.hpp
│   │   │   ├── bmp280_calibration.hpp
│   │   │   ├── bmp280_compensator.hpp
│   │   │   ├── bmp280_register_map.hpp
│   │   │   ├── interfaces/i_bmp280_sensor.hpp
│   │   │   └── mocks/mock_bmp280_sensor.hpp
│   │   ├── src/
│   │   ├── host_test/test_bmp280_math/
│   │   ├── host_test/test_bmp280_sensor/
│   │   └── test_apps/test_build/
│   ├── button_input/
│   │   ├── CMakeLists.txt
│   │   ├── include/
│   │   │   ├── button_event.hpp
│   │   │   ├── button_config.hpp
│   │   │   ├── button_click_detector.hpp
│   │   │   ├── gpio_button_input.hpp
│   │   │   ├── interfaces/i_button_input.hpp
│   │   │   └── mocks/mock_button_input.hpp
│   │   ├── src/
│   │   ├── host_test/test_button_input/
│   │   └── test_apps/test_build/
│   ├── thermometer_ui/
│   │   ├── CMakeLists.txt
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
│   │   ├── src/
│   │   ├── host_test/test_thermometer_ui/
│   │   └── test_apps/test_build/
│   └── thermometer_app/
│       ├── CMakeLists.txt
│       ├── include/thermometer_app.hpp
│       ├── src/thermometer_app.cpp
│       ├── host_test/test_thermometer_app/
│       └── test_apps/test_build/
├── main/
│   ├── CMakeLists.txt
│   ├── main.cpp
│   ├── composition_root.hpp
│   └── composition_root.cpp
└── test_apps/
    ├── test_build/
    └── integration_public/
```

## 4. Componentes e responsabilidades

| Componente | Responsabilidade | Depende de |
| :--- | :--- | :--- |
| `hal` | Interfaces, implementações e mocks de GPIO, I2C, timer, SysRom e FreeRTOS | IDF |
| `display_gfx` | Driver SSD1306, framebuffer, fontes e `IGraphicsContext` | `esp_lcd` (não-Linux) |
| `bmp280` | Compensação inteira, calibração, init/read via I2C | `hal` |
| `button_input` | FSM de debounce/clique e adaptador GPIO | `hal` |
| `thermometer_ui` | Modos, formatação, renderização e controle de UI | `display_gfx` |
| `thermometer_app` | Orquestração da tarefa, sem hardware concreto | `bmp280`, `button_input`, `thermometer_ui`, `hal` |
| `main` | Composition root e `app_main` | todos os componentes concretos |

### Classes principais

| Classe | Responsabilidade | Linhas estimadas |
| :--- | :--- | :--- |
| `Bmp280Calibration` | Parse dos 24 bytes de calibração | ~90 |
| `Bmp280Compensator` | Compensação Bosch em inteiros | ~130 |
| `Bmp280Sensor` | Init, reset, config e leitura via `II2cHAL` | ~220 |
| `ButtonClickDetector` | FSM pura de debounce e clique | ~120 |
| `GpioButtonInput` | Adaptador `IGpioHAL` + `ITimerHAL` | ~100 |
| `ScreenModeCycler` | Ciclo entre três modos | ~50 |
| `MeasurementFormatter` | Formatação sem `float` | ~120 |
| `TemperatureScreenRenderer` | Layout de temperatura | ~65 |
| `PressureScreenRenderer` | Layout de pressão | ~65 |
| `CombinedScreenRenderer` | Layout combinado | ~95 |
| `ScreenPresenter` | Seleciona renderer e faz flush | ~90 |
| `UiController` | Modo, cadência e dirty flag | ~150 |
| `ThermometerApp` | Tarefa periódica e orquestração | ~220 |
| `CompositionRoot` | Montagem das dependências | ~160 |

## 5. HAL local e portabilidade para IDF v6.0.2

### 5.1 Subconjunto copiado

Copiar do `smart-farm-hub/components/idf_hals` somente o necessário:

- `i_hal_gpio.hpp` e `hal_gpio.*`
- `i_hal_i2c.hpp` e `hal_i2c.*`
- `i_hal_timer.hpp` e `hal_timer.*`
- `i_hal_sys_rom.hpp` e `hal_sys_rom.*`
- `i_hal_freertos.hpp` e `hal_freertos.*`
- Mocks correspondentes

Não copiar: touch, ADC, NVS, PCNT, SNTP, sleep, system time. Isso elimina dependências que não funcionam ou não são necessárias no C3.

### 5.2 Adaptações necessárias no v6.0.2

| Problema | Adaptação |
| :--- | :--- |
| Componente `driver` é legado e retorna cedo no Linux | Não depender de `driver`. Usar `esp_driver_gpio`, `esp_driver_i2c`, `esp_timer`, `esp_rom` |
| `i_hal_gpio.hpp` inclui `driver/gpio.h` | Remover o include da interface. Usar tipos simples (`int` para pino, `bool` para pull-up/pull-down) |
| `hal_gpio.cpp` inclui `driver/gpio.h` | Compilar apenas em target não-Linux; no Linux, testes usam `MockHalGpio` |
| `i_hal_i2c.hpp` depende de `driver/i2c_master.h` | Manter `__has_include` e fallback de typedefs para Linux, como já existe no `idf_hals` |
| `i_hal_freertos.hpp` inclui headers FreeRTOS | Testes de host devem rodar no target Linux do ESP-IDF, não em CMake puro |
| `esp_lcd` não é construído no Linux | No host, `HalDisplaySsd1306` usa o caminho dummy existente |
| `display_gfx` requer `driver` | Trocar por `esp_lcd` (e, se necessário, `esp_driver_gpio` e `esp_driver_i2c`) |
| `esp_lcd_panel_io_i2c_config_t` e `esp_lcd_panel_dev_config_t` têm campos novos | Os campos usados existem no v6.0.2; inicializar a struct com zero e atribuir campo a campo |
| Designated initializers em C++ | Substituir por atribuições simples para evitar dependência do dialeto C++ |
| `esp_lcd` no C3 | Verificar no `test_build` as dependências `esp_hal_lcd`, `esp_driver_spi` e `esp_driver_parlio` |

### 5.3 Interfaces mínimas

| Interface | Métodos |
| :--- | :--- |
| `IGpioHAL` | `config_input(int pin, bool pull_up, bool pull_down)`, `get_level(int pin)`, `reset_pin(int pin)` |
| `II2cHAL` | `new_master_bus`, `master_bus_add_device`, `master_transmit`, `master_transmit_receive`, `master_probe`, `master_bus_reset`, `del_master_bus`, `master_bus_rm_device` |
| `ITimerHAL` | `get_time_us()` |
| `ISysRomHAL` | `delay_us(uint32_t)` |
| `IHalFreertos` | `task_create`, `task_delay`, `task_delete`, `task_get_stack_high_water_mark` |

Todas as interfaces usam `esp_err_t` e tipos simples. Nenhum header de hardware entra no domínio.

## 6. Fluxo de execução

```mermaid
flowchart LR
    BTN[Botão mecânico] --> GPIO[GpioButtonInput]
    GPIO --> APP[ThermometerApp]
    BMP[BMP280] --> SENSOR[Bmp280Sensor]
    SENSOR --> APP
    APP --> CTRL[UiController]
    CTRL --> PRES[ScreenPresenter]
    PRES --> GFX[FramebufferGraphicsContext]
    GFX --> OLED[SSD1306]
```

Ciclo da tarefa:

1. A cada 20 ms, ler o botão.
2. Em `SHORT_PRESS`, avançar o modo e marcar dirty.
3. A cada 1000 ms, ler o BMP280 e atualizar `MeasurementView`.
4. Se dirty, renderizar e fazer flush.
5. `task_delay(20 ms)`.

O `ThermometerApp` é o único dono do I2C, do GPIO e do display. Não há mutex na v1.

## 7. Contratos principais

| Contrato | Semântica |
| :--- | :--- |
| `IBmp280Sensor::init()` | Lê chip ID, faz soft reset, lê calibração e configura o sensor |
| `IBmp280Sensor::read(Bmp280Sample&)` | Lê 6 bytes de dados e compensa |
| `Bmp280Sample` | `temperature_centi_c` (`int32_t`) e `pressure_pa` (`uint32_t`) |
| `Bmp280Config` | Endereço, oversampling, filtro, standby e modo; default 0x76 |
| `IButtonInput::poll(now_ms)` | Retorna `NONE`, `SHORT_PRESS` ou `LONG_PRESS` |
| `ScreenMode` | `TEMPERATURE`, `PRESSURE`, `COMBINED` |
| `MeasurementView` | `valid`, `temperature_centi_c`, `pressure_pa` |
| `MeasurementFormatter` | Formata °C e hPa sem `float` |
| `IScreenRenderer::render(view, gfx)` | Desenha o layout do modo |
| `ScreenPresenter::present(mode, view)` | Limpa, seleciona renderer e faz flush |
| `UiController` | Controla modo, cadência de 1 s e dirty flag |
| `ThermometerApp::run_once(now_ms)` | Um passo testável do loop |

## 8. Estratégia de testes

| Tipo | Como executar | Cobertura |
| :--- | :--- | :--- |
| Lógica pura | `idf.py -C host_test/test_<componente> -T linux build` | Calibração, compensação, formatação, FSM do botão, ciclagem de modos |
| Sensor | Target Linux + `MockHalI2c` + `MockHalSysRom` | Sequência de init, chip ID errado, NACK, leitura de 6 bytes |
| Renderização | Target Linux + `FramebufferGraphicsContext` + `HalDisplaySsd1306` dummy | Inspeção de `get_buffer()` para textos, linhas e posições |
| App | Target Linux + mocks de sensor, botão, timer e FreeRTOS | Cadência, troca de modo, dirty flag, estado inválido |
| On-target | `test_apps/test_build` com `esp32c3` | Compilação e dependências do IDF 6.0.2 |
| Integração | `test_apps/integration_public` com Unity | Bring-up real, quando o hardware chegar |

Testes de host usam o modelo do `battery_monitor`: projeto ESP-IDF com target Linux e `gtest`.

## 9. Ordem de implementação

1. Criar o projeto ESP-IDF v6.0.2 para `esp32c3`.
2. Copiar o subconjunto de HAL para `components/hal` e adaptar ao v6.0.2.
3. Criar os mocks e validar o build Linux do `hal`.
4. Copiar o `display_gfx` para `components/display_gfx` e ajustar o CMake.
5. Validar os host tests existentes do `display_gfx` no v6.0.2.
6. Implementar `bmp280` puro com TDD e vetores do datasheet.
7. Implementar `bmp280` I2C com TDD e `MockHalI2c`.
8. Implementar `button_input` com TDD.
9. Implementar `thermometer_ui` com TDD.
10. Implementar `thermometer_app` com TDD.
11. Criar `main`, `CompositionRoot` e `app_main`.
12. Criar `test_apps/test_build` para `esp32c3`.
13. Fazer o bring-up com hardware real.

## 10. Riscos e atenções

| Risco | Mitigação |
| :--- | :--- |
| GPIO8/GPIO9 são strapping pins | Pull-ups externos e teste de boot; fallback para GPIO6/GPIO7 |
| `esp_lcd` no C3 | Validar no `test_build`; se falhar, isolar o painel I2C ou usar driver mínimo próprio |
| `std::vector` no framebuffer | Uma alocação de ~1 KB no init; aceitável na v1. Trocar por buffer estático se necessário |
| Designated initializers | Usar atribuições campo a campo no `display_gfx` |
| Endereço do BMP280 desconhecido | Default 0x76 e scan I2C no bring-up |
| OLED sem pino de reset | `rst_gpio = -1`; o driver usa reset por comando |
| Latência do botão | FSM local com debounce de 25 ms, sem double-click |
| Stack da tarefa | 4096 bytes; monitorar `task_get_stack_high_water_mark` (retorna bytes) |

## 11. Próximos passos

1. Copiar o subconjunto de HAL e o `display_gfx` para `components/`.
2. Registrar a origem e a data da cópia em `components/hal/README.md` e `components/display_gfx/README.md`.
3. Executar o `test_build` vazio para `esp32c3` e confirmar as dependências do `esp_lcd`.
4. Iniciar o TDD por `bmp280` (calibração e compensação).
