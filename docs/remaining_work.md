# Trabalho restante — bmp280-thermometer

Levantamento do que falta para concluir o projeto, com base em `docs/architecture.md`,
`docs/bmp280_blueprint.md`, `docs/history_blueprint.md` e `docs/pressure_reducer_blueprint.md`.

## 1. Resumo do estado atual

Já implementado e com testes de host:

- Driver BMP280: calibração, compensação inteira, init/read via `II2cHAL`.
- Histórico rolante de mín/máx (24 h, 7 d, 30 d, 1 ano) com `RollingExtremes` e `HistoryAggregator`.
- Persistência NVS incremental: `IHalNvs`, `HalNvs`, `MockHalNvs`, `NvsHistoryStore`.
- `ThermometerApp` com amostragem periódica alimentando o histórico.
- `CompositionRoot`/`main` inicializando NVS, I2C, BMP280 e task cooperativa.
- `PressureReducer` (classe pura) com testes.
- Teste on-target de persistência/restauração NVS do histórico sem BMP280 (Unity).
- `test_apps/test_build` na raiz validando link no ESP32-C3.

Pendente:

- Componente de visor (`display_gfx`) e UI (`thermometer_ui`).
- Integração completa no app (botão + visor + reducer para exibição).
- Bring-up em hardware real.
- Proteção contra leitura inválida/sentinel do BMP280 (`0x80000`).

## 2. Visor — `components/display_gfx` (pendente)

Não existe `components/display_gfx` no repositório.

- [ ] Copiar/portar `display_gfx` do `smart-farm-hub` para `components/display_gfx`.
- [ ] Ajustar CMake para ESP-IDF v6.0.2 (`esp_lcd` em vez de `driver`; validar deps no C3).
- [ ] Adaptar `HalDisplaySsd1306` (I2C, endereço 0x3C, `rst_gpio = -1`, reset por comando).
- [ ] Validar/portar os testes de host existentes do `display_gfx`.
- [ ] Validar build no target (ESP32-C3).
- [ ] Confirmar I2C compartilhado com o BMP280 (bus único, sem criar/remover devices em runtime).
- [ ] Hardening (baixo risco; init tende a ser única no `CompositionRoot`): em `HalDisplaySsd1306::init()`, guardar `initialized_` cedo/retornar `ESP_OK` se já inicializado; em qualquer falha após criar `io_handle_`/`panel_handle_`, chamar `esp_lcd_panel_del`/`esp_lcd_panel_io_del` conforme o caso e zerar ponteiros (evita leak/reuso parcial em retry na mesma instância).

Referência: `docs/architecture.md`, seções 2, 4, 5.2 e 9 (etapas 6-7).

## 3. Botão — `components/button_input` (concluído, integração pendente)

Implementado em `components/button_input` (blueprint: `docs/button_input_blueprint.md`), com testes de host.

- [x] Implementar `ButtonClickDetector` (FSM pura de debounce e clique) com TDD host.
- [x] Implementar `GpioButtonInput` (adaptador `IGpioHAL`; tempo injetado por `poll(now_ms)`), polling sem ISR.
- [x] Config: active-low para GND, pull-up interno, GPIO default 10, debounce 10-20 ms.
- [x] Expor interface `IButtonInput` e mock exportável em `include/mocks/`.
- [x] Tratar eventos `NONE`, `SHORT_PRESS`, `LONG_PRESS` (sem double-click na v1).
- [x] Testes host da FSM e do adaptador com mocks.

Referência: `docs/architecture.md`, seções 2, 4 e 9 (etapa 8).

## 4. UI — `components/thermometer_ui` (pendente)

Não existe `components/thermometer_ui` no repositório.

- [ ] `ScreenMode` (`TEMPERATURE`, `PRESSURE`, `COMBINED`) e `ScreenModeCycler`.
- [ ] `MeasurementView` (`valid`, `temperature_centi_c`, `pressure_pa`).
- [ ] `MeasurementFormatter` sem `float` (°C e hPa).
- [ ] Renderers: `TemperatureScreenRenderer`, `PressureScreenRenderer`, `CombinedScreenRenderer`.
- [ ] `IScreenRenderer` + mock exportável.
- [ ] `ScreenPresenter` (limpa, seleciona renderer, flush).
- [ ] `UiController` (modo, cadência, dirty flag).
- [ ] Testes host de formatação, ciclagem e renderização (inspeção do framebuffer).
- [ ] Build no target com `display_gfx`.

Referência: `docs/architecture.md`, seções 4, 6 e 9 (etapa 9).

## 5. Integração no app (pendente)

`ThermometerApp`/`CompositionRoot` hoje fazem amostragem + histórico, mas não há UI/botão.

### 5.1 Botão e ciclagem de tela (etapa 8 do histórico)

- [ ] `CompositionRoot` instanciar botão e UI e injetar em `ThermometerApp`.
- [ ] No loop: ler botão (`poll(now_ms)`), em `SHORT_PRESS` avançar modo e marcar dirty.
- [ ] Atualizar `MeasurementView` a partir da amostra válida mais recente.
- [ ] Renderizar/flush apenas quando dirty (ou quando dado muda).

### 5.2 `PressureReducer` (apenas exibição)

- [ ] Integrar `PressureReducer` **somente na exibição** (pressão ao nível do mar).
- [ ] **Manter histórico/NVS em pressão de estação** (decisão de robustez).
- [ ] Definir origem da altitude (config estática inicial; UI/persistência depois).
- [ ] Em falha de conversão, exibir estado indisponível sem contaminar histórico.
- [ ] Exibir opcionalmente pressão de estação e/ou reduzida.

Referência: `docs/pressure_reducer_blueprint.md`, seções 5 e 8.

## 6. Proteção contra leitura inválida do BMP280 (pendente, adendo)

Documentado em `docs/architecture.md` e `docs/bmp280_blueprint.md`; não implementado.

- [ ] Rejeitar ADC bruto `0x80000` (temperatura e pressão; valor inválido/não medido).
- [ ] Considerar clamp de faixa física plausível antes de aceitar a amostra:
  - temperatura: -40,00..85,00 °C;
  - pressão: 300..1100 hPa.
- [ ] Garantir que leitura rejeitada não chegue a `PressureReducer`, UI nem histórico.
- [ ] Testes host com raw sentinel e valores fora de faixa.

Observação: erros de I2C já são propagados/descartados e o caminho é inteiro (sem `NaN`),
mas uma leitura "bem-sucedida" corrompida pode contaminar mín/máx sem essa guarda.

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

1. `display_gfx` (portar + build target + testes host).
2. ~~`button_input` (TDD host).~~ (concluído)
3. `thermometer_ui` (TDD host + build target).
4. Integração no `ThermometerApp`/`CompositionRoot` (botão + render + dirty flag).
5. Integrar `PressureReducer` na exibição.
6. Guarda de leitura inválida do BMP280.
7. Bring-up e power-cycle real no hardware.
