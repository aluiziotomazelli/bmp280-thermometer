# Blueprint — `button_input` (botão mecânico com polling)

## 1. Objetivo

Definir o componente `components/button_input` para o botão mecânico do termômetro, usado
apenas para **alternar a tela** (temperatura, pressão, combinada) e eventualmente acionar
uma ação secundária no long-press.

O componente isola:

- a **FSM de debounce/clique** em uma classe pura (`ButtonClickDetector`), sem HAL, sem
  tempo interno e sem headers de hardware;
- um **adaptador fino** (`GpioButtonInput`) que lê o `IGpioHAL` e traduz o nível elétrico
  para o estado lógico do detector.

O adaptador publica a interface `IButtonInput`, consumida pelo `ThermometerApp` e
substituível por `MockButtonInput` nos testes de host.

Este blueprint porta a **lógica de FSM** do `Button` do `smart-farm-hub`
(`components/ui_inputs`) para este projeto, descartando o acoplamento de hardware e as
features fora de escopo. Não se porta `rotary_encoder`, `touch_button` nem `switch`.

## 2. Análise de trade-off: classe única vs. duas classes

O `Button` do `smart-farm-hub` recebe `IGpioHAL&` + `ITimerHAL&` diretamente e implementa
tudo em um único arquivo (~191 linhas): FSM, configuração de GPIO e leitura de tempo.

O plano deste projeto (`docs/architecture.md` §4) especifica duas classes:
`ButtonClickDetector` (FSM pura) e `GpioButtonInput` (adaptador `IGpioHAL`).

| Critério | `Button` único (smart-farm-hub) | Duas classes (este blueprint) |
| :--- | :--- | :--- |
| Separação de responsabilidades | FSM + HW + fonte de tempo juntos | FSM pura isolada do adaptador |
| Teste host da FSM | Exige mocks de GPIO e timer | Valores puros (`bool pressed`, `now_ms`), sem mocks |
| Vazamento de tipo de HW | `gpio_num_t` e `gpio_config_t` no header | Apenas `int pin`; HW confinado em `src/` do adaptador |
| Escopo de eventos | Inclui double/very-long/timeout/erro (não usados na v1) | `NONE`, `SHORT_PRESS`, `LONG_PRESS` |
| Tamanho de arquivo | ~191 linhas em um arquivo | ~110 (FSM) + ~55 (adaptador), ambos < 300 |
| Portabilidade/reuso | Baixo (preso a `gpio_num_t`) | FSM reutilizável; adaptador fino |
| Esforço de porte | Baixo, porém com dívida embutida | Médio, alinhado à arquitetura |

**Decisão:** adotar as duas classes do plano. A FSM do `Button` do smart-farm-hub é
portada para dentro de `ButtonClickDetector`, mas o adaptador e o núcleo são separados.
As features `DOUBLE_CLICK`, `VERY_LONG_CLICK`, `HOLD_REPEAT`, `TIMEOUT` e `ERROR_STATE`
não entram na v1 (ver `docs/architecture.md` §3 e §7).

### 2.1 Decisão sobre a fonte de tempo (`ITimerHAL`)

`docs/remaining_work.md` §3 cita `GpioButtonInput` como "adaptador `IGpioHAL` +
`ITimerHAL`", mas o contrato fixado na arquitetura é `IButtonInput::poll(now_ms)` e o loop
já chama `ThermometerApp::run_once(now_ms)` (o `CompositionRoot::run` já deriva `now_ms`
do `ITimerHAL`). Há uma pequena inconsistência documental.

**Decisão:** `poll(uint32_t now_ms)` recebe o tempo do chamador e o `GpioButtonInput`
depende **apenas de `IGpioHAL`**. Assim:

- não há fonte de tempo duplicada nem leitura de timer dentro do adaptador;
- o adaptador é determinístico (o teste injeta `now_ms`);
- o `ITimerHAL` permanece onde já vive: no loop cooperativo (`CompositionRoot`).

A alternativa (injetar `ITimerHAL` e expor `poll()` sem argumento) reintroduz o
acoplamento de tempo que este blueprint remove; por isso não é adotada.

## 3. Decisões fixadas

| Item | Decisão |
| :--- | :--- |
| Componente | `components/button_input` |
| Classes | `ButtonClickDetector` (FSM pura) + `GpioButtonInput` (adaptador) |
| Interface | `IButtonInput` (`init()`, `poll(now_ms)`) + `MockButtonInput` exportável |
| Leitura | Polling a cada 10-20 ms, sem ISR |
| Eventos | `NONE`, `SHORT_PRESS`, `LONG_PRESS` (sem double-click na v1) |
| Polaridade | `active_low` configurável (default: active-low para GND) |
| Pull | Interno: active-low -> pull-up; active-high -> pull-down; via `IGpioHAL::config_input` |
| Pino | `int` (default de app: GPIO10); sem `gpio_num_t` no domínio |
| Tempo | Injetado via `poll(uint32_t now_ms)`; `ITimerHAL` não é dependência do adaptador |
| Long-press | Emitido ao **cruzar** o limiar com o botão ainda pressionado (latch), uma vez |
| Debounce | `uint32_t debounce_ms` (10-20 ms na v1) |
| Erros | `esp_err_t` apenas em `init()`; o caminho `poll()` não falha |
| Headers de HW | Nenhum; `esp_err.h` só em `IButtonInput`; `i_hal_gpio.hpp` só no adaptador |
| Nomenclatura | Classes `PascalCase`; métodos/variáveis `snake_case`; membros `snake_case_` |
| Submódulos | Nenhum. Código portado/copiado para `components/button_input` |

## 4. Estrutura de arquivos

```text
components/button_input/
├── CMakeLists.txt
├── include/
│   ├── button_event.hpp
│   ├── button_config.hpp
│   ├── button_click_detector.hpp
│   ├── gpio_button_input.hpp
│   ├── interfaces/
│   │   └── i_button_input.hpp
│   └── mocks/
│       └── mock_button_input.hpp
└── src/
    ├── button_click_detector.cpp
    └── gpio_button_input.cpp
```

## 5. Contrato público

```cpp
// components/button_input/include/button_event.hpp
#pragma once

namespace button_input {

enum class ButtonEvent
{
    NONE,
    SHORT_PRESS,
    LONG_PRESS
};

} // namespace button_input
```

```cpp
// components/button_input/include/button_config.hpp
#pragma once

#include <cstdint>

namespace button_input {

struct ButtonConfig
{
    uint32_t debounce_ms{20};
    uint32_t long_press_ms{1000};
};

} // namespace button_input
```

```cpp
// components/button_input/include/button_click_detector.hpp
#pragma once

#include <cstdint>

#include "button_config.hpp"
#include "button_event.hpp"

namespace button_input {

class ButtonClickDetector
{
public:
    explicit ButtonClickDetector(ButtonConfig config = ButtonConfig{});

    // `pressed` é o estado elétrico já normalizado (true = pressionado).
    ButtonEvent update(bool pressed, uint32_t now_ms);
    void reset();

private:
    enum class State
    {
        IDLE,
        DEBOUNCE_PRESS,
        PRESSED,
        DEBOUNCE_RELEASE
    };

    ButtonConfig config_;
    State state_{State::IDLE};
    uint32_t press_start_ms_{0};
    uint32_t release_start_ms_{0};
    bool long_emitted_{false};
};

} // namespace button_input
```

```cpp
// components/button_input/include/interfaces/i_button_input.hpp
#pragma once

#include <cstdint>

#include "button_event.hpp"
#include "esp_err.h"

namespace button_input {

class IButtonInput
{
public:
    virtual ~IButtonInput() = default;

    virtual esp_err_t init() = 0;
    virtual ButtonEvent poll(uint32_t now_ms) = 0;
};

} // namespace button_input
```

```cpp
// components/button_input/include/mocks/mock_button_input.hpp
#pragma once

#include "gmock/gmock.h"
#include "interfaces/i_button_input.hpp"

namespace button_input {

class MockButtonInput : public IButtonInput
{
public:
    MOCK_METHOD(esp_err_t, init, (), (override));
    MOCK_METHOD(ButtonEvent, poll, (uint32_t now_ms), (override));
};

} // namespace button_input
```

```cpp
// components/button_input/include/gpio_button_input.hpp
#pragma once

#include "button_click_detector.hpp"
#include "button_config.hpp"
#include "interfaces/i_button_input.hpp"
#include "interfaces/i_hal_gpio.hpp"

namespace button_input {

class GpioButtonInput : public IButtonInput
{
public:
    GpioButtonInput(
        idf_hals::IGpioHAL& gpio,
        int pin,
        bool active_low,
        ButtonConfig config = ButtonConfig{});

    esp_err_t init() override;
    ButtonEvent poll(uint32_t now_ms) override;

private:
    bool read_pressed();

    idf_hals::IGpioHAL& gpio_;
    int pin_;
    bool active_low_;
    ButtonClickDetector detector_;
    bool initialized_{false};
};

} // namespace button_input
```

Notas:
- A FSM e os tipos de evento/config **não** incluem `esp_err.h` nem headers de hardware.
- O adaptador usa `int pin` (não `gpio_num_t`) e confina `i_hal_gpio.hpp` ao seu header
  de implementação, sem expor `gpio_config_t`.
- `MockButtonInput` mantém o mesmo nível de dependência da interface (`esp_err_t` +
  `ButtonEvent`), consistente com os demais mocks do projeto.

## 6. FSM do `ButtonClickDetector`

Estados: `IDLE`, `DEBOUNCE_PRESS`, `PRESSED`, `DEBOUNCE_RELEASE`.

Transições por tick (`update(pressed, now_ms)`):

| Estado | Condição | Próximo estado | Evento |
| :--- | :--- | :--- | :--- |
| `IDLE` | `pressed` | `DEBOUNCE_PRESS` (`press_start_ms_ = now_ms`) | `NONE` |
| `DEBOUNCE_PRESS` | `!pressed` | `IDLE` (glitch) | `NONE` |
| `DEBOUNCE_PRESS` | `now_ms - press_start_ms_ >= debounce_ms` | `PRESSED` | `NONE` |
| `PRESSED` | `!pressed` | `DEBOUNCE_RELEASE` (`release_start_ms_ = now_ms`) | `NONE` |
| `PRESSED` | `!long_emitted_ && now_ms - press_start_ms_ >= long_press_ms` | `PRESSED` (`long_emitted_ = true`) | `LONG_PRESS` |
| `DEBOUNCE_RELEASE` | `pressed` | `PRESSED` (bounce; mantém `press_start_ms_`) | `NONE` |
| `DEBOUNCE_RELEASE` | `now_ms - release_start_ms_ >= debounce_ms` | `IDLE` | `SHORT_PRESS` se `!long_emitted_`, senão `NONE` |

Regras:
- `LONG_PRESS` é emitido **enquanto o botão ainda está pressionado**, ao cruzar o
  limiar, e apenas uma vez (latch `long_emitted_`). Isso dá resposta imediata e evita
  esperar o release.
- O release de um long-press não gera `SHORT_PRESS`.
- Subtrações `uint32_t` são seguras contra wrap-around (~49,7 dias); não comparar com
  `int`/`int64_t` intermediário.
- `reset()` limpa `state_`, os tempos e `long_emitted_`.

## 7. Adaptador `GpioButtonInput`

- `init()`:
  - se já inicializado, retorna `ESP_OK`;
  - chama `gpio_.config_input(pin_, active_low_, !active_low_)` (active-low -> pull-up;
    active-high -> pull-down);
  - propaga o `esp_err_t`; em sucesso marca `initialized_ = true`.
- `poll(now_ms)`:
  - se `!initialized_`, retorna `NONE` sem tocar no GPIO;
  - `read_pressed()` = `active_low_ ? (gpio_.get_level(pin_) == 0)
    : (gpio_.get_level(pin_) == 1)`;
  - delega para `detector_.update(pressed, now_ms)` e retorna o evento.

Não há `deinit()` na v1 (o app mantém o botão vivo durante toda a execução).

## 8. Integração de build

- `components/button_input/CMakeLists.txt`:

  ```cmake
  idf_component_register(
      SRCS
          "src/button_click_detector.cpp"
          "src/gpio_button_input.cpp"
      INCLUDE_DIRS
          "include"
          "include/interfaces"
          "include/mocks"
      REQUIRES
          idf_hals
  )

  if(IDF_TARGET STREQUAL "linux")
      target_compile_options(${COMPONENT_LIB} PRIVATE --coverage)
      target_link_options(${COMPONENT_LIB} PRIVATE --coverage)
  endif()
  ```

- `host_test/test_thermometer/CMakeLists.txt`: adicionar
  `../../components/button_input` em `EXTRA_COMPONENT_DIRS` e `button_input` em
  `COMPONENTS`.
- `host_test/test_thermometer/main/CMakeLists.txt`: adicionar
  `test_button_click_detector.cpp` e `test_gpio_button_input.cpp` em `SRCS`, e
  `button_input` em `REQUIRES`.
- `CMakeLists.txt` da raiz e `main/CMakeLists.txt`: adicionar `button_input` somente na
  etapa de integração no app (seção 5.1 do `docs/remaining_work.md`), não para os testes
  do componente.

## 9. Testes (host, TDD)

### 9.1 FSM pura — `test_button_click_detector.cpp`

Sem mocks. Alimenta `(bool pressed, uint32_t now_ms)` diretamente.

Casos mínimos:
- pressão inicial sem evento (`NONE`) até confirmar debounce;
- glitch de press (< `debounce_ms`) volta a `IDLE` sem evento;
- `SHORT_PRESS` emitido após o debounce de release;
- `LONG_PRESS` emitido ao cruzar `long_press_ms` com o botão pressionado, uma única vez;
- long-press seguido de release não emite `SHORT_PRESS`;
- bounce durante `DEBOUNCE_RELEASE` volta para `PRESSED` sem perder o `press_start_ms_`;
- fronteira `now - start == debounce_ms` é aceita (`>=`);
- `debounce_ms = 0` e `long_press_ms = 0` para casos de fronteira;
- wrap-around de `now_ms` (início próximo de `UINT32_MAX`);
- `reset()` limpa estado e latch.

### 9.2 Adaptador — `test_gpio_button_input.cpp`

Usa `NiceMock<idf_hals::MockGpioHAL>`. Sem mock de timer (tempo é argumento).

Casos mínimos:
- `init()` chama `config_input(pin, true, false)` para active-low e
  `config_input(pin, false, true)` para active-high;
- `init()` propaga erro do GPIO e `poll()` continua retornando `NONE` sem inicializar;
- `poll()` traduz nível -> `pressed` conforme a polaridade;
- sequência de níveis ao longo de `now_ms` produz `SHORT_PRESS`/`LONG_PRESS` corretos;
- `poll()` antes de `init()` retorna `NONE` sem chamar `get_level`.

Sem testes de task/RTOS: o componente é Type 1 (lógica pura + adaptador síncrono).

## 10. Passos de implementação (TDD)

1. Scaffold de `components/button_input/` (CMake, `include/`, `include/interfaces/`,
   `include/mocks/`, `src/`) e registro no host test.
2. Criar os contratos puros: `button_event.hpp`, `button_config.hpp`.
3. RED: escrever `test_button_click_detector.cpp` com os casos da seção 9.1.
4. GREEN: implementar `button_click_detector.hpp/.cpp` conforme a seção 6.
5. RED: escrever `test_gpio_button_input.cpp` com `MockGpioHAL` (seção 9.2).
6. GREEN: criar `i_button_input.hpp`, `mock_button_input.hpp`, `gpio_button_input.hpp/.cpp`.
7. Rodar `idf.py -C host_test/test_thermometer build` e executar o `.elf`.
8. `clang-format -i` em todos os arquivos criados/modificados.
9. (Depois) integrar no `ThermometerApp`/`CompositionRoot`: injetar `IButtonInput&`,
   chamar `poll(now_ms)` no loop e, em `SHORT_PRESS`, avançar o modo e marcar dirty.

## 11. Riscos e limites

| Risco | Mitigação |
| :--- | :--- |
| Vazamento de tipo de HW no domínio | FSM pura; `int pin`; `i_hal_gpio.hpp` só no adaptador |
| Fonte de tempo duplicada | Tempo injetado via `poll(now_ms)`; sem `ITimerHAL` no adaptador |
| Latência do botão | Debounce 10-20 ms + polling de 20 ms no loop cooperativo |
| Long-press só reagir no release | Emitir `LONG_PRESS` ao cruzar o limiar (latch) |
| Wrap-around de `now_ms` | Subtração `uint32_t` feita corretamente; teste dedicado |
| Bounce no release confundir clique | `DEBOUNCE_RELEASE` volta a `PRESSED` mantendo `press_start_ms_` |
| Escopo crescer para double-click | Fora da v1; enum e FSM limitados a três eventos |
| Pull interno insuficiente em ruído | Permitir futura config sem pull interno; pull-up externo no bring-up |
