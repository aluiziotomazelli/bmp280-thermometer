# Architectural Blueprint: Thermometer UI — Domínio Puro (Etapa 1)

## 1. Executive Summary & Design Rationale
- Este blueprint cobre **apenas o domínio/UI pura** (sem HAL, sem ESP-IDF, sem FreeRTOS, sem renderização), para habilitar TDD host rápido (<10 ms) e manter SRP.
- Unidades pequenas e grep-friendly: cada tipo com responsabilidade única (`ScreenMode`/ciclagem, `MeasurementView`, formatação).
- Formatação **sem `float`**: opera sobre inteiros já usados no projeto (`temperature_centi_c`, `pressure_pa`) e produz strings determinísticas.
- **Display pequeno (OLED 128x64) + fonte de valor numérica:** a fonte `font14x22_num` contém apenas dígitos e símbolos limitados (`espaço`, `%`, `-`, `.`, `0-9`), sem letras. Por isso os formatadores de valor retornam **somente o número** (sem sufixo `C`/`hPa`); unidade/label é responsabilidade da camada de renderização (etapa 2), usando fonte pequena (`font5x7`/`font8x12`).
- **Precisão de exibição:** temperatura com 1 casa decimal (`23.4`) é suficiente para uso normal; pressão em hPa inteiro (`1013`) é legível e evita ruído visual.
- **Pressão de estação vs. nível do mar:** o BMP280 fornece pressão absoluta/estação e o histórico/NVS permanece em **pressão de estação**. A conversão para nível do mar (`PressureReducer`) é responsabilidade da **UI/orquestração** (somente para exibição). O formatter/render **não** converte pressão; eles apenas recebem/formatam/desenham o valor já decidido para exibição.
- O domínio não conhece `IGraphicsContext`/display; isso fica para a etapa 2 (renderers/presenter/controller).
- **Submodule Impact Alert:** NONE (sem alteração em `idf_hals` ou outros submódulos).

## 2. Component & Class Decomposition (SRP)
| Class / Interface | File Path | Responsibility | Est. Lines | Dependencies (Injected) |
| :--- | :--- | :--- | :--- | :--- |
| `ScreenMode` | `components/thermometer_ui/include/screen_mode.hpp` | Enum `enum class` dos modos de tela (`TEMPERATURE`, `PRESSURE`, `COMBINED`) | ~25 | None |
| `ScreenModeCycler` | `components/thermometer_ui/include/screen_mode_cycler.hpp` / `components/thermometer_ui/src/screen_mode_cycler.cpp` | Ciclagem pura de modo (próximo/anterior), sem estado global | ~45 | None |
| `MeasurementView` | `components/thermometer_ui/include/measurement_view.hpp` | DTO/struct pura da medição atual para UI (`valid`, `temperature_centi_c`, `sea_level_pressure_pa`) | ~30 | None |
| `MeasurementFormatter` | `components/thermometer_ui/include/measurement_formatter.hpp` / `components/thermometer_ui/src/measurement_formatter.cpp` | Formatação inteira para exibição numérica (`23.4`, `1013`), sem `float`/`printf` float e sem sufixo de unidade | ~140 | None |
| `Mock` (não aplicável) | — | Não há interface de domínio nesta etapa; mocks entram na etapa 2 (`IScreenRenderer`) | 0 | — |

> Nota de orçamento: todos os arquivos ficam bem abaixo de 300 linhas. `MeasurementFormatter` é o maior por tratar sinal/arredondamento/zero-padding/indisponível.

## 3. Architecture & Dependency Diagram
```mermaid
classDiagram
    direction TB

    class ScreenMode {
        <<enum class>>
        TEMPERATURE
        PRESSURE
        COMBINED
    }

    class ScreenModeCycler {
        +next(mode: ScreenMode) ScreenMode
        +previous(mode: ScreenMode) ScreenMode
        +first() ScreenMode
    }

    class MeasurementView {
        +bool valid
        +int32_t temperature_centi_c
        +int32_t sea_level_pressure_pa
    }

    class MeasurementFormatter {
        +format_temperature_deci_c(out: char*, out_size: size_t, centi_c: int32_t) FormatStatus
        +format_pressure_hpa_int(out: char*, out_size: size_t, pressure_pa: int32_t) FormatStatus
        +format_invalid_temperature(out: char*, out_size: size_t) FormatStatus
        +format_invalid_pressure(out: char*, out_size: size_t) FormatStatus
    }

    class FormatStatus {
        <<enum class>>
        OK
        INVALID_ARGUMENT
        BUFFER_TOO_SMALL
    }

    ScreenModeCycler --> ScreenMode
    MeasurementFormatter --> FormatStatus
    MeasurementFormatter ..> MeasurementView : formats fields
```

## 4. Public Interface Contracts (Header Signatures)

```cpp
// components/thermometer_ui/include/screen_mode.hpp
#pragma once

#include <cstdint>

enum class ScreenMode : uint8_t
{
    TEMPERATURE = 0,
    PRESSURE,
    COMBINED,
};
```

```cpp
// components/thermometer_ui/include/screen_mode_cycler.hpp
#pragma once

#include "screen_mode.hpp"

class ScreenModeCycler
{
public:
    static ScreenMode first();
    static ScreenMode next(ScreenMode mode);
    static ScreenMode previous(ScreenMode mode);
};
```

```cpp
// components/thermometer_ui/include/measurement_view.hpp
#pragma once

#include <cstdint>

struct MeasurementView
{
    bool valid{false};
    int32_t temperature_centi_c{0};     // centi-degrees Celsius (e.g. 2345 = 23.45 C)
    int32_t sea_level_pressure_pa{0};   // pressure to display, in Pa (sea-level reduced)
};
```

```cpp
// components/thermometer_ui/include/measurement_formatter.hpp
#pragma once

#include <cstddef>
#include <cstdint>

enum class FormatStatus : uint8_t
{
    OK = 0,
    INVALID_ARGUMENT,
    BUFFER_TOO_SMALL,
};

class MeasurementFormatter
{
public:
    // Formats centi-degC as deci-degC with 1 decimal: "23.4", "-0.6".
    // Numeric-only output (no unit suffix) for compatibility with font14x22_num.
    // Rounding: half away from zero from centi-C to deci-C.
    static FormatStatus format_temperature_deci_c(char* out, size_t out_size, int32_t centi_c);

    // Formats pressure in Pa as integer hPa: "1013".
    // Numeric-only output (no unit suffix). Conversion is integer-only with rounding
    // half away from zero: hpa = round(pa / 100).
    static FormatStatus format_pressure_hpa_int(char* out, size_t out_size, int32_t pressure_pa);

    // Formats unavailable measurement placeholders (numeric-only).
    static FormatStatus format_invalid_temperature(char* out, size_t out_size); // "--.-"
    static FormatStatus format_invalid_pressure(char* out, size_t out_size);    // "----"
};
```

### Contrato de formatação (normativo)
- **Temperatura (`centi_c`, entrada em centi-°C):**
  - Objetivo de exibição: 1 casa decimal (`deci-°C`), sem sufixo de unidade.
  - Conversão inteira com arredondamento *half away from zero*: `abs_deci = (abs(centi_c) + 5) / 10`; sinal `-` apenas quando `centi_c < 0` e o valor arredondado não for zero.
  - Formato: `<inteiro>.<frac1>` (ex.: `"23.5"`, `"0.0"`, `"-0.6"`).
  - Exemplos: `2345 -> "23.5"`, `2344 -> "23.4"`, `-56 -> "-0.6"`, `0 -> "0.0"`.
- **Pressão (`pressure_pa`, entrada em Pa para exibição):**
  - Objetivo de exibição: hPa inteiro, sem sufixo de unidade.
  - O valor recebido deve ser a **pressão de exibição** (tipicamente pressão reduzida ao nível do mar), calculada pela UI/orquestração via `PressureReducer`; o formatter **não** converte estação->nível do mar.
  - Conversão inteira com arredondamento *half away from zero*: `abs_hpa = (abs(pressure_pa) + 50) / 100`; sinal `-` apenas quando negativo e valor arredondado não for zero (domínio físico inválido, mas formato defensivo).
  - Formato: `<inteiro>` (ex.: `"1013"`).
  - Exemplos: `101325 -> "1013"`, `101375 -> "1014"`, `100000 -> "1000"`.
- **Inválido:** `MeasurementView.valid == false` => usar placeholders numéricos (`"--.-"`, `"----"`); formatadores numéricos não inferem validade. Se a conversão estação->nível do mar falhar, a UI/orquestração marca a pressão como indisponível (não usa valor contaminado).
- **Unidade/label:** não faz parte do formatter. A UI (etapa 2) desenha unidade/label separadamente (ex.: `C`, `hPa`, `TEMP`) com `font5x7`/`font8x12`; o símbolo `°` pode ser omitido ou desenhado como primitiva gráfica.
- **Erros:** `out == nullptr` ou `out_size == 0` => `INVALID_ARGUMENT`; buffer insuficiente => `BUFFER_TOO_SMALL` e conteúdo de saída não confiável (implementação deve escrever `'\0'` quando houver ao menos 1 byte).
- **Sem alocação dinâmica**, sem `std::string`, sem `float/double`, sem locale.
- **Robustez numérica:** cálculo de valor absoluto deve ser seguro para `INT32_MIN` (não negar diretamente `int32_t`).

## 5. Testing Strategy Plan
- **Host Pure Logic Tests (`host_test/test_thermometer/main/test_measurement_formatter.cpp`):**
  - Temperatura positiva/zero/negativa: `2345 -> "23.5"`, `2344 -> "23.4"`, `0 -> "0.0"`, `-56 -> "-0.6"`, `-105 -> "-1.1"` (ou caso equivalente de arredondamento).
  - Limites de inteiro: `INT32_MAX`/`INT32_MIN` (sem overflow/UB; saída determinística).
  - Pressão Pa->hPa inteiro: `101325 -> "1013"`, `101375 -> "1014"`, `100000 -> "1000"`, `0 -> "0"`.
  - Placeholders inválidos: `"--.-"` e `"----"`.
  - Erros: `nullptr`, `out_size == 0`, buffer pequeno (exato no limite e limite-1).
  - Saída sempre NUL-terminated quando `out_size > 0`.
- **Host Pure Logic Tests (`host_test/test_thermometer/main/test_screen_mode_cycler.cpp`):**
  - `first()` retorna `TEMPERATURE`.
  - `next()` cicla `TEMPERATURE -> PRESSURE -> COMBINED -> TEMPERATURE`.
  - `previous()` cicla inverso; wrap-around correto.
  - Robustez: valor enum fora do range (cast) retorna `first()` (comportamento defensivo definido).
- **Host Task Tests (`test_<name>_task.cpp`):** Not needed (domínio puro, sem concorrência).
- **On-Target Tests (`test_apps/`):** Not needed para esta etapa (sem hardware). Apenas garantir inclusão no build de host; `test_build` target permanece inalterado até integração.

## 6. Ordered Implementation Steps (For `tdd-builder`)
1. Criar componente `components/thermometer_ui/` com `CMakeLists.txt` mínimo (SRCS/INCLUDE_DIRS; sem REQUIRES ESP-IDF para domínio puro; registrar também no host test).
2. **Red:** adicionar `test_screen_mode_cycler.cpp` com casos de ciclo/wrap/defensivo; registrar no `host_test/test_thermometer/main/CMakeLists.txt`.
3. **Green:** implementar `screen_mode.hpp` + `screen_mode_cycler.hpp/.cpp` com mapeamento explícito (sem depender de aritmética frágil fora do enum conhecido).
4. **Red:** adicionar `test_measurement_formatter.cpp` cobrindo conversões, arredondamento, sinais, placeholders e erros de buffer.
5. **Green:** implementar `measurement_view.hpp` + `measurement_formatter.hpp/.cpp` (inteiro puro, sem `float`, sem `snprintf` com `%f`).
6. **Refactor:** extrair helper interno pequeno (ex.: `format_u32_decimal` / composição de sinal) se necessário para manter funções < 30 linhas; manter nomes grep-friendly.
7. Validar: `idf.py -C host_test/test_thermometer build` e executar `./host_test/test_thermometer/build/test_thermometer.elf`.
8. Formatar: `clang-format -i` nos arquivos novos/alterados.
9. (Etapa seguinte, fora deste blueprint) expandir `ScreenMode` para telas de histórico (`HIST_TEMP_24H/7D/30D/365D/ALL`, `HIST_PRESS_*` ou modelo equivalente) e criar renderers/UI controller sobre `IGraphicsContext` + `HistoryAggregator`.

## 7. Extensão Recomendada (contexto do projeto, não implementar nesta etapa)
- O projeto precisa de mais telas além das 3 iniciais: min/máx 24h na tela de temperatura e telas para 7d/30d/365d/total (temperatura e pressão), além de gráfico futuro das 24h.
- Ajuste recomendado no domínio quando evoluir: substituir/expandir `ScreenMode` para cobrir histórico (ex.: `TEMP_NOW`, `PRESS_NOW`, `TEMP_HIST_7D`, `TEMP_HIST_30D`, `TEMP_HIST_365D`, `TEMP_HIST_ALL`, equivalentes de pressão, ou um modelo por eixo+período) e adicionar `HistoryView` (DTO com `HistoryExtremes` por período + `all_time`).
- O ring de 24h (`RollingExtremes<1440>`, bucket 60s) guarda min/máx por minuto e cobre a janela de 24h, **mas não garante 1440 pontos preenchidos** (gaps por boot/falta de amostras/salto temporal; buckets vazios são ignorados). Para gráfico futuro será necessária API de leitura cronológica/iterável por índice temporal e política de gaps/valor plotado (min/max/média/último) — etapa separada.
- Para o gráfico/telas numéricas futuras, manter o contrato numérico compatível com `font14x22_num` (dígitos/`-`/`.`/espaço) e renderizar unidades/textos com fonte pequena.
- **Pressão exibida:** manter `sea_level_pressure_pa` (ou campo equivalente de exibição) no view; a conversão estação->nível do mar é feita pela UI/orquestração via `PressureReducer` usando temperatura atual/altitude configurada. Histórico/NVS continua em pressão de estação.
