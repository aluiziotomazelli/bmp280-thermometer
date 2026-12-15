# Trabalho restante — bmp280-thermometer

Levantamento do que falta para concluir o projeto, com base em `docs/architecture.md`,
`docs/bmp280_blueprint.md`, `docs/history_blueprint.md` e `docs/pressure_reducer_blueprint.md`.

## 1. Resumo do estado atual

Já implementado e com testes de host:

- Driver BMP280: calibração, compensação inteira, init/read via `II2cHAL`.
- Guarda de leitura inválida do BMP280: rejeita ADC bruto `0x80000` (temp/pressão) e faixa plausível (-40,00..85,00 °C, 300..1100 hPa) antes de expor a amostra.
- Histórico rolante de mín/máx (24 h, 7 d, 30 d, 1 ano) com `RollingExtremes` e `HistoryAggregator`.
- Persistência NVS incremental: `IHalNvs`, `HalNvs`, `MockHalNvs`, `NvsHistoryStore`.
- `ThermometerApp` com amostragem periódica alimentando o histórico (pressão de estação).
- `PressureReducer` (classe pura) com testes; integrado na exibição (nível do mar), com altitude estática inicial (`0 m`).
- `display_gfx` portado (`HalDisplaySsd1306`, framebuffer, fontes) e validado em host/target.
- `button_input` (`ButtonClickDetector` + `GpioButtonInput`, polling/FSM sem ISR) com testes de host.
- `thermometer_ui` (domínio + render/presenter/controller), com validade separada de temperatura/pressão no `MeasurementView`.
- `CompositionRoot`/`main` integrando NVS, I2C compartilhado, BMP280, display, botão, UI, reducer e task cooperativa (20 ms).
- Teste on-target de persistência/restauração NVS do histórico sem BMP280 (Unity).
- `test_apps/test_build` na raiz validando link no ESP32-C3.

Pendente:

- Bring-up/validação em hardware real.
- Definição final/origem configurável da altitude (hoje estática no código).
- Higiene/debt técnico (acoplamento `esp_err.h` em interfaces de domínio, docs/README/CHANGELOG).

## 2. Visor — `components/display_gfx` (concluído)

Implementado em `components/display_gfx` (portado do `smart-farm-hub`), com testes de host.

- [x] Portar `display_gfx` para `components/display_gfx`.
- [x] Ajustar CMake para ESP-IDF v6.0.2 (`esp_lcd` + `esp_driver_i2c`; sem `driver` legado).
- [x] Adaptar `HalDisplaySsd1306` (I2C, endereço 0x3C, `rst_gpio = -1`, reset por comando).
- [x] Portar/validar testes de host do `display_gfx`.
- [x] Validar build no target (ESP32-C3).
- [x] Confirmar I2C compartilhado com o BMP280 (bus único criado no `CompositionRoot`; display/sensor usam o mesmo bus).
- [ ] Hardening (baixo risco; init tende a ser única no `CompositionRoot`): em `HalDisplaySsd1306::init()`, guardar `initialized_` cedo/retornar `ESP_OK` se já inicializado; em qualquer falha após criar `io_handle_`/`panel_handle_`, chamar `esp_lcd_panel_del`/`esp_lcd_panel_io_del` conforme o caso e zerar ponteiros (evita leak/reuso parcial em retry na mesma instância).

Referência: `docs/architecture.md`, seções 2, 4, 5.2 e 9 (etapas 6-7).

## 3. Botão — `components/button_input` (concluído)

Implementado em `components/button_input` (blueprint: `docs/button_input_blueprint.md`), com testes de host.

- [x] Implementar `ButtonClickDetector` (FSM pura de debounce e clique) com TDD host.
- [x] Implementar `GpioButtonInput` (adaptador `IGpioHAL`; tempo injetado por `poll(now_ms)`), polling sem ISR.
- [x] Config: active-low para GND, pull-up interno, GPIO default 10, debounce 10-20 ms.
- [x] Expor interface `IButtonInput` e mock exportável em `include/mocks/`.
- [x] Tratar eventos `NONE`, `SHORT_PRESS`, `LONG_PRESS` (sem double-click na v1).
- [x] Testes host da FSM e do adaptador com mocks.
- [x] Integrar no `CompositionRoot`/loop cooperativo (`SHORT_PRESS` cicla tela).

Referência: `docs/architecture.md`, seções 2, 4 e 9 (etapa 8).

## 4. UI — `components/thermometer_ui` (concluído)

Implementado em `components/thermometer_ui` (blueprints: `docs/thermometer_ui_domain_blueprint.md`, `docs/thermometer_ui_render_blueprint.md`), com testes de host.

- [x] `ScreenMode` (`TEMPERATURE`, `PRESSURE`, `COMBINED`) e `ScreenModeCycler`.
- [x] `MeasurementView` com validade separada (`temperature_valid`, `pressure_valid`, `temperature_centi_c`, `sea_level_pressure_pa`).
- [x] `MeasurementFormatter` sem `float` (°C 1 casa, hPa inteiro; placeholders `"--.-"` / `"----"`).
- [x] Renderers: `TemperatureScreenRenderer`, `PressureScreenRenderer`, `CombinedScreenRenderer`.
- [x] `IScreenRenderer` + mock exportável.
- [x] `ScreenPresenter` (limpa, seleciona renderer, flush).
- [x] `UiController` (modo, cadência, dirty flag; dirty por mudança de valor/validade).
- [x] Testes host de formatação, ciclagem e renderização (inspeção do framebuffer), incluindo validade parcial (temp válida + pressão inválida).
- [x] Build no target com `display_gfx`.

Referência: `docs/architecture.md`, seções 4, 6 e 9 (etapa 9).

## 5. Integração no app (concluído na v1)

`ThermometerApp`/`CompositionRoot` fazem amostragem + histórico + UI/botão/display.

### 5.1 Botão e ciclagem de tela (etapa 8)

- [x] `CompositionRoot` instancia botão, display, UI e reducer.
- [x] No loop: lê botão (`poll(now_ms)`), em `SHORT_PRESS` avança modo e marca dirty.
- [x] Atualiza `MeasurementView` a partir da amostra válida mais recente.
- [x] Renderiza/flush apenas quando dirty e respeita intervalo mínimo; `mark_rendered()` só após flush OK.

### 5.2 `PressureReducer` (apenas exibição)

- [x] Integrar `PressureReducer` **somente na exibição** (pressão ao nível do mar).
- [x] **Manter histórico/NVS em pressão de estação** (decisão de robustez).
- [x] Definir origem da altitude (config estática inicial `0 m` no `CompositionRoot`).
- [x] Em falha de conversão, manter temperatura válida e exibir pressão indisponível (sem contaminar histórico).
- [ ] Exibir opcionalmente pressão de estação e/ou reduzida (decisão de UI futura).
- [ ] Tornar altitude configurável/persistida (se necessário).

Referência: `docs/pressure_reducer_blueprint.md`, seções 5 e 8.

## 6. Proteção contra leitura inválida do BMP280 (concluído)

Documentado em `docs/architecture.md` e `docs/bmp280_blueprint.md`; implementado no `Bmp280Sensor`.

- [x] Rejeitar ADC bruto `0x80000` (temperatura e pressão; valor inválido/não medido).
- [x] Rejeitar faixa física plausível antes de aceitar a amostra:
  - temperatura: -40,00..85,00 °C;
  - pressão: 300..1100 hPa.
- [x] Garantir que leitura rejeitada não chegue a `PressureReducer`, UI nem histórico (`read()` retorna erro e não sobrescreve `out`; `ThermometerApp` ignora erro).
- [x] Testes host com raw sentinel e valores fora de faixa.

Observação: erros de I2C já são propagados/descartados; a guarda cobre leituras "bem-sucedidas" porém corrompidas/sentinel.

## 7. Bring-up e validação em hardware real (pendente)

- [ ] Validar I2C em GPIO8/GPIO9 (strapping pins): pull-ups externos e boot estável.
- [ ] Detectar endereço do BMP280 (0x76/0x77) e do OLED (0x3C) no barramento.
- [ ] Confirmar OLED + BMP280 + botão no ESP32-C3.
- [ ] Validar power-cycle real do app completo (não só do teste de histórico).
- [ ] Monitorar stack da task (`task_get_stack_high_water_mark`) e memória do histórico.
- [ ] Repetir teste on-target de histórico após `erase_flash`.

Referência: `docs/architecture.md`, seções 2 e 9 (etapa 14).

## 8. Higiene/deuda técnica

- [ ] Resolver acoplamento conhecido: `esp_err.h` em interfaces de domínio
      (`i_bmp280_sensor.hpp`, `i_history_store.hpp`, `pressure_reducer.hpp`).
- [ ] Mover `PressureReducer` para o local definitivo, se o componente `thermometer_app`
      crescer demais (hoje está em `components/thermometer_app`).
- [ ] Atualizar `README`/`CHANGELOG` e badges quando as etapas fecharem.

## 9. Ordem sugerida

1. ~~`display_gfx` (portar + build target + testes host).~~ (concluído)
2. ~~`button_input` (TDD host).~~ (concluído)
3. ~~`thermometer_ui` (TDD host + build target).~~ (concluído)
4. ~~Integração no `ThermometerApp`/`CompositionRoot` (botão + render + dirty flag).~~ (concluído)
5. ~~Integrar `PressureReducer` na exibição.~~ (concluído, altitude estática inicial)
6. ~~Guarda de leitura inválida do BMP280.~~ (concluído)
7. Bring-up e power-cycle real no hardware.
8. Altitude configurável/persistida e ajustes de UI (opcional).
