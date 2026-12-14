# Architectural Blueprint: Thermometer UI — Renderização / Presenter / Controller (Etapa 2)

## 1. Executive Summary & Design Rationale
- Este blueprint cobre a **etapa 2** do `thermometer_ui`: renderização sobre `IGraphicsContext`/`IHalDisplay` já existentes, seleção de tela e controle de dirty/cadência. A etapa 1 (domínio puro: `ScreenMode`, `ScreenModeCycler`, `MeasurementView`, `MeasurementFormatter`) já está implementada.
- Mantém SRP e arquivos pequenos/grep-friendly: um renderer por modo, um presenter para orquestrar clear/draw/flush, um controller puro para estado de UI.
- **Sem HAL/ESP-IDF no domínio de decisão:** `UiController` e renderers dependem apenas de interfaces/tipos do projeto (`IGraphicsContext`, `IScreenRenderer`, DTOs). Nenhum `esp_*`/`freertos/*`/`driver/*` em lógica de UI.
- **Fonte numérica grande sem letras:** `font14x22_num` suporta dígitos/símbolos limitados (`0-9`, espaço, `%`, `-`, `.`) e **não** tem letras (`C`, `hPa`, `°`). Valores numéricos usam `font14x22_num`; unidades/labels usam `font5x7`/`font8x12` (ou primitiva gráfica para `°`).
- **Pressão exibida = nível do mar:** `MeasurementView.sea_level_pressure_pa` já contém a pressão de exibição. A conversão estação->nível do mar é feita pela UI/orquestração via `PressureReducer` antes de atualizar a view. Renderer/formatter **não** convertem pressão. Histórico/NVS permanece em pressão de estação.
- **Renderização dirty-driven:** redesenhar/flush apenas quando houver mudança de modo ou atualização de medição (ou refresh forçado por política de cadência no controller). Evita flicker e I2C desnecessário.
- **Submodule Impact Alert:** NONE (sem alteração em `idf_hals` ou outros submódulos).

## 2. Component & Class Decomposition (SRP)

| Class / Interface | File Path | Responsibility | Est. Lines | Dependencies (Injected) |
| :--- | :--- | :--- | :--- | :--- |
| `IScreenRenderer` | `components/thermometer_ui/include/interfaces/i_screen_renderer.hpp` | Contrato puro de renderização de uma tela no `IGraphicsContext` | ~35 | None |
| `MockScreenRenderer` | `components/thermometer_ui/include/mocks/mock_screen_renderer.hpp` | GMock exportável para testes do presenter/controller | ~25 | `IScreenRenderer` |
| `TemperatureScreenRenderer` | `components/thermometer_ui/include/temperature_screen_renderer.hpp` / `src/temperature_screen_renderer.cpp` | Desenha tela de temperatura (valor + label/unidade; futuro: min/máx 24h) | ~90 | `MeasurementFormatter` (static), `IGraphicsContext` via arg |
| `PressureScreenRenderer` | `components/thermometer_ui/include/pressure_screen_renderer.hpp` / `src/pressure_screen_renderer.cpp` | Desenha tela de pressão nível do mar (valor + label/unidade) | ~90 | `MeasurementFormatter` (static), `IGraphicsContext` via arg |
| `CombinedScreenRenderer` | `components/thermometer_ui/include/combined_screen_renderer.hpp` / `src/combined_screen_renderer.cpp` | Desenha temperatura + pressão na mesma tela (layout compacto 128x64) | ~120 | `MeasurementFormatter` (static), `IGraphicsContext` via arg |
| `ScreenPresenter` | `components/thermometer_ui/include/screen_presenter.hpp` / `src/screen_presenter.cpp` | Limpa, seleciona renderer por `ScreenMode`, renderiza e faz `flush()` | ~90 | `IGraphicsContext&`, refs para renderers (ou tabela injetada) |
| `UiController` | `components/thermometer_ui/include/ui_controller.hpp` / `src/ui_controller.cpp` | Estado de UI: modo atual, `MeasurementView`, dirty flag, política de refresh por cadência | ~90 | `ScreenModeCycler` (static) / nenhum HAL |
| (existente) `ScreenMode` / `ScreenModeCycler` | `components/thermometer_ui/include/screen_mode*.hpp` | Domínio já implementado | ~60 | None |
| (existente) `MeasurementView` / `MeasurementFormatter` | `components/thermometer_ui/include/measurement_*.hpp` | Domínio já implementado | ~150 | None |

> Orçamento: todos os arquivos novos previstos < 150 linhas (< 300). Se `CombinedScreenRenderer` crescer com layout/histórico, extrair helper de layout (`screen_layout.hpp`) antes de passar de 200 linhas.

## 3. Architecture & Dependency Diagram

```mermaid
classDiagram
    direction TB

    class IGraphicsContext {
        <<interface>>
        +clear(color)
        +draw_string(...)
        +draw_string_centered(...)
        +flush() esp_err_t
        +set_font(...)
    }

    class IScreenRenderer {
        <<interface>>
        +render(gfx: IGraphicsContext&, view: MeasurementView) void
    }

    class MockScreenRenderer {
        +render(gfx, view)
    }

    class MeasurementView {
        +bool valid
        +int32_t temperature_centi_c
        +int32_t sea_level_pressure_pa
    }

    class MeasurementFormatter {
        +format_temperature_deci_c(...)
        +format_pressure_hpa_int(...)
        +format_invalid_temperature(...)
        +format_invalid_pressure(...)
    }

    class TemperatureScreenRenderer
    class PressureScreenRenderer
    class CombinedScreenRenderer

    class ScreenPresenter {
        -gfx: IGraphicsContext&
        -temperature_renderer: IScreenRenderer&
        -pressure_renderer: IScreenRenderer&
        -combined_renderer: IScreenRenderer&
        +present(mode: ScreenMode, view: MeasurementView) esp_err_t
    }

    class UiController {
        -mode_: ScreenMode
        -view_: MeasurementView
        -dirty_: bool
        -last_render_ms_: uint32_t
        +on_short_press() void
        +on_measurement(view: MeasurementView) void
        +should_render(now_ms: uint32_t, min_interval_ms: uint32_t) bool
        +mark_rendered(now_ms: uint32_t) void
        +mode() ScreenMode
        +measurement() MeasurementView
    }

    class ScreenModeCycler {
        +next(mode) ScreenMode
    }

    IScreenRenderer <|.. MockScreenRenderer
    IScreenRenderer <|.. TemperatureScreenRenderer
    IScreenRenderer <|.. PressureScreenRenderer
    IScreenRenderer <|.. CombinedScreenRenderer

    TemperatureScreenRenderer ..> MeasurementFormatter
    PressureScreenRenderer ..> MeasurementFormatter
    CombinedScreenRenderer ..> MeasurementFormatter
    TemperatureScreenRenderer ..> IGraphicsContext
    PressureScreenRenderer ..> IGraphicsContext
    CombinedScreenRenderer ..> IGraphicsContext
    TemperatureScreenRenderer ..> MeasurementView

    ScreenPresenter --> IGraphicsContext
    ScreenPresenter --> IScreenRenderer
    ScreenPresenter ..> ScreenMode
    ScreenPresenter ..> MeasurementView

    UiController ..> ScreenModeCycler
    UiController ..> ScreenMode
    UiController o-- MeasurementView
```

## 4. Public Interface Contracts (Header Signatures)

```cpp
// components/thermometer_ui/include/interfaces/i_screen_renderer.hpp
#pragma once

#include "i_graphics_context.hpp"
#include "measurement_view.hpp"

class IScreenRenderer
{
public:
    virtual ~IScreenRenderer() = default;

    // Draws the screen content into gfx. Does not clear/flush; presenter owns that.
    virtual void render(IGraphicsContext& gfx, const MeasurementView& view) = 0;
};
```

```cpp
// components/thermometer_ui/include/mocks/mock_screen_renderer.hpp
#pragma once

#include <gmock/gmock.h>

#include "interfaces/i_screen_renderer.hpp"

class MockScreenRenderer : public IScreenRenderer
{
public:
    MOCK_METHOD(void, render, (IGraphicsContext & gfx, const MeasurementView& view), (override));
};
```

```cpp
// components/thermometer_ui/include/temperature_screen_renderer.hpp
#pragma once

#include "interfaces/i_screen_renderer.hpp"

class TemperatureScreenRenderer : public IScreenRenderer
{
public:
    void render(IGraphicsContext& gfx, const MeasurementView& view) override;
};
```

```cpp
// components/thermometer_ui/include/pressure_screen_renderer.hpp
#pragma once

#include "interfaces/i_screen_renderer.hpp"

class PressureScreenRenderer : public IScreenRenderer
{
public:
    void render(IGraphicsContext& gfx, const MeasurementView& view) override;
};
```

```cpp
// components/thermometer_ui/include/combined_screen_renderer.hpp
#pragma once

#include "interfaces/i_screen_renderer.hpp"

class CombinedScreenRenderer : public IScreenRenderer
{
public:
    void render(IGraphicsContext& gfx, const MeasurementView& view) override;
};
```

```cpp
// components/thermometer_ui/include/screen_presenter.hpp
#pragma once

#include "esp_err.h"

#include "i_graphics_context.hpp"
#include "interfaces/i_screen_renderer.hpp"
#include "measurement_view.hpp"
#include "screen_mode.hpp"

class ScreenPresenter
{
public:
    ScreenPresenter(IGraphicsContext& gfx,
                    IScreenRenderer& temperature_renderer,
                    IScreenRenderer& pressure_renderer,
                    IScreenRenderer& combined_renderer);

    // Clears framebuffer, renders selected mode, flushes to display.
    esp_err_t present(ScreenMode mode, const MeasurementView& view);

private:
    IScreenRenderer& renderer_for(ScreenMode mode);

    IGraphicsContext& gfx_;
    IScreenRenderer& temperature_renderer_;
    IScreenRenderer& pressure_renderer_;
    IScreenRenderer& combined_renderer_;
};
```

```cpp
// components/thermometer_ui/include/ui_controller.hpp
#pragma once

#include <cstdint>

#include "measurement_view.hpp"
#include "screen_mode.hpp"

class UiController
{
public:
    explicit UiController(ScreenMode initial_mode = ScreenMode::TEMPERATURE);

    void on_short_press();                      // cycles mode and marks dirty
    void on_measurement(const MeasurementView& view); // stores view; marks dirty when value changes
    bool should_render(uint32_t now_ms, uint32_t min_interval_ms) const;
    void mark_rendered(uint32_t now_ms);        // clears dirty and stores render timestamp

    ScreenMode mode() const;
    const MeasurementView& measurement() const;
    bool is_dirty() const;

private:
    static bool measurement_changed(const MeasurementView& a, const MeasurementView& b);

    ScreenMode mode_;
    MeasurementView view_{};
    bool dirty_{true};           // first frame should render
    bool has_rendered_{false};
    uint32_t last_render_ms_{0};
};
```

### Contratos de comportamento (normativo)
- **`IScreenRenderer::render`**: não chama `clear()` nem `flush()`; desenha apenas conteúdo. Isso permite composição e testes simples.
- **`ScreenPresenter::present`**: sempre executa `clear()` -> `renderer_for(mode).render(...)` -> `flush()`. Retorna o `esp_err_t` de `flush()`; seleção de renderer inválida cai em `TEMPERATURE` (defensivo).
- **Renderers**:
  - usam `MeasurementFormatter` para obter strings numéricas;
  - se `view.valid == false`, exibem placeholders (`--.-` / `----`);
  - valor principal com `font14x22_num`; label/unidade com `font5x7` ou `font8x12`;
  - não usam `snprintf("%f")`, não usam float, não incluem headers ESP-IDF.
- **Layout (128x64, guia inicial):**
  - `TemperatureScreenRenderer`: label pequeno `"TEMP"` (topo), valor grande `"23.4"` central, unidade pequena `"C"` próxima ao valor (sem `°`).
  - `PressureScreenRenderer`: label `"PRESS"`/`"SEA"` (topo), valor grande `"1013"`, unidade `"hPa"`.
  - `CombinedScreenRenderer`: duas linhas/blocos compactos (temp acima, pressão abaixo) com fonte numérica legível e labels pequenos; priorizar legibilidade sobre decoração.
- **`UiController`**:
  - `on_short_press()` -> `ScreenModeCycler::next(mode_)` + `dirty_ = true`.
  - `on_measurement()` -> atualiza `view_`; marca dirty apenas se `valid/temp/sea_level_pressure_pa` mudou (evita redraw inútil).
  - `should_render()` -> `dirty_ && (!has_rendered_ || (now_ms - last_render_ms_) >= min_interval_ms)` com aritmética `uint32_t` wrap-safe.
  - `mark_rendered()` só após `present()` bem-sucedido (responsabilidade do chamador/orquestração).
- **Pressão nível do mar**: calculada fora desta etapa (orquestração/`ThermometerApp`) com `PressureReducer`; falha de conversão => view de pressão indisponível (placeholder), sem tocar histórico/NVS.

## 5. Testing Strategy Plan

- **Host Pure Logic Tests (`host_test/test_thermometer/main/test_ui_controller.cpp`):**
  - estado inicial dirty (primeiro frame), modo inicial `TEMPERATURE`.
  - `on_short_press()` cicla modo e marca dirty.
  - `on_measurement()` marca dirty só quando muda; mesma medição não marca.
  - `should_render()` respeita `min_interval_ms` e wrap de `uint32_t`.
  - `mark_rendered()` limpa dirty e libera próximo render após intervalo/mudança.
- **Host Pure Logic/Render Tests (`host_test/test_thermometer/main/test_temperature_screen_renderer.cpp`):**
  - com `FramebufferGraphicsContext` real + `NiceMock<MockHalDisplay>`: renderiza valor válido (`23.4`) e placeholder (`--.-`).
  - verifica que pixels foram desenhados (buffer não vazio / região esperada alterada) e que `flush` não é chamado pelo renderer.
  - verifica label pequena desenhada com fonte pequena (smoke por pixels em região de label).
- **Host Pure Logic/Render Tests (`host_test/test_thermometer/main/test_pressure_screen_renderer.cpp`):**
  - valor `"1013"` e placeholder `"----"`.
  - usa `sea_level_pressure_pa` da view (contrato de exibição).
- **Host Pure Logic/Render Tests (`host_test/test_thermometer/main/test_combined_screen_renderer.cpp`):**
  - renderiza ambos os valores quando válidos.
  - inválido mostra placeholders sem crash.
- **Host Pure Logic/Presenter Tests (`host_test/test_thermometer/main/test_screen_presenter.cpp`):**
  - `present()` chama `clear`/desenho/`flush` (sequência observável via `MockHalDisplay::flush_buffer` + estado do buffer).
  - seleciona renderer correto por modo (`MockScreenRenderer` para asserts de dispatch; teste separado com renderers reais).
  - propaga erro de `flush()`.
  - modo inválido (defensivo) usa renderer de temperatura.
- **On-Target Tests (`test_apps/`):** Not needed nesta etapa (sem novo hardware). `test_build` target permanece válido; integração real entra na etapa de composição.

## 6. Ordered Implementation Steps (For `tdd-builder`)

1. **Red:** criar `test_ui_controller.cpp` (dirty inicial, ciclo de modo, medição muda/não muda, cadência/wrap). Registrar fonte no `host_test/test_thermometer/main/CMakeLists.txt`.
2. **Green:** implementar `ui_controller.hpp/.cpp` (puro, sem HAL/tempo do sistema; `now_ms` por parâmetro).
3. **Red:** criar `test_screen_presenter.cpp` com `MockScreenRenderer` + `FramebufferGraphicsContext`/`MockHalDisplay`; cobrir seleção de modo, clear+flush e propagação de erro.
4. **Green:** implementar `interfaces/i_screen_renderer.hpp`, `mocks/mock_screen_renderer.hpp`, `screen_presenter.hpp/.cpp`.
5. **Red:** criar testes de renderer de temperatura/pressão (buffer real, `MockHalDisplay`), cobrindo valor válido e inválido.
6. **Green:** implementar `temperature_screen_renderer.hpp/.cpp` e `pressure_screen_renderer.hpp/.cpp` usando `MeasurementFormatter` + `font14x22_num` para valor + `font5x7/8x12` para label.
7. **Red:** criar teste de `CombinedScreenRenderer`.
8. **Green:** implementar `combined_screen_renderer.hpp/.cpp` (layout compacto 128x64).
9. **Refactor:** extrair helper interno de desenho de "valor + label" se houver duplicação (manter < 30 linhas/função e < 300 linhas/arquivo); manter nomes grep-friendly.
10. **Build/registro:** atualizar `components/thermometer_ui/CMakeLists.txt` (SRCS) e CMake de host tests (se necessário) mantendo domínio puro sem REQUIRES ESP-IDF.
11. **Validação:** `source /home/german/esp/esp-idf-v6.0.2/export.sh && idf.py -C host_test/test_thermometer build` e `./host_test/test_thermometer/build/test_thermometer.elf`.
12. **Formato:** `clang-format -i` em todos os `.hpp/.cpp` novos/alterados.
13. (Etapa seguinte) integrar `UiController` + `ScreenPresenter` no `ThermometerApp`/`CompositionRoot` (botão `SHORT_PRESS`, `on_measurement` com pressão reduzida por `PressureReducer`, render/flush só quando `should_render()`/dirty).

## 7. Risks & Constraints
- **Risco de fonte:** tentar desenhar `C`/`hPa`/`°` com `font14x22_num` vai produzir glyphs vazios/incorretos. Mitigação: valor numérico e label/unidade com fontes diferentes.
- **Risco de acoplamento de pressão:** converter pressão no renderer/formatter contaminaria camadas. Mitigação: `MeasurementView.sea_level_pressure_pa` já vem pronto para exibição; conversão só na orquestração.
- **Risco de flicker/I2C excessivo:** redraw por loop. Mitigação: dirty flag + intervalo mínimo.
- **Escopo futuro (não implementar aqui):** telas de histórico (24h min/máx já desejado na tela TEMP; 7d/30d/365d/total) e gráfico 24h. O ring de 24h tem min/máx por minuto (1440 buckets) mas pode ter gaps; para gráfico será necessária API cronológica dedicada.
