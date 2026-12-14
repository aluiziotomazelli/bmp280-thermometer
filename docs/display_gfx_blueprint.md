# Blueprint — `display_gfx` (SSD1306 OLED, porte do smart-farm-hub)

## 1. Objetivo

Portar o componente `display_gfx` do `smart-farm-hub` para
`components/display_gfx` neste repositório, mantendo a arquitetura
(framebuffer 1-bpp + HAL de display por interface) e ajustando o build
para **ESP-IDF v6.0.2 / ESP32-C3** e para o modelo de host tests Linux do IDF
usado neste projeto.

O componente entrega:

- `IHalDisplay` (contrato de hardware) e `HalDisplaySsd1306` (implementação
  SSD1306 via `esp_lcd`, I2C, endereço 0x3C, `rst_gpio = -1`, reset por comando).
- `IGraphicsContext` e `FramebufferGraphicsContext` (framebuffer em formato
  de página SSD1306, desenho de pixel/linha/retângulo/texto/bitmap).
- Fontes monoespaçadas (`font5x7`, `font8x12`, `font14x22_num`) usadas pelo
  renderizador.

Não há lógica de tela de termômetro aqui: `thermometer_ui` consome
`IGraphicsContext`/`IHalDisplay` deste componente.

## 2. Origem (smart-farm-hub) e escopo do porte

Fonte: `/home/german/dev/workspaces/smart-farm/smart-farm-hub/components/display_gfx`.

| Item no origem | Ação |
| :--- | :--- |
| `include/interfaces/i_hal_display.hpp` | Portar; manter contrato; avaliar mock exportável |
| `include/interfaces/i_graphics_context.hpp` | Portar |
| `include/hal_display_ssd1306.hpp/.cpp` | Portar; ajustar CMake/deps v6.0.2 e initializer C++ |
| `include/framebuffer_graphics_context.hpp/.cpp` | Portar; sem mudança funcional |
| `include/fonts/font_def.hpp`, `font5x7.hpp`, `font8x12.hpp`, `font14x22_num.hpp` | Portar (usados pelos testes/renderer) |
| `host_test/` (projeto próprio) | **Não copiar o projeto**; portar casos para `host_test/test_thermometer/main/` |
| `examples/`, `.github/`, `idf_component.yml`, `README` do componente | Não portar (repo local, não submódulo) |
| `host_test/common/mock_hal_display.hpp` | Promover a `include/mocks/mock_hal_display.hpp` (exportável) |

## 3. Decisões fixadas

| Item | Decisão |
| :--- | :--- |
| Componente | `components/display_gfx` (código copiado, sem submódulo) |
| Display | SSD1306 128x64, endereço 0x3C, I2C compartilhado com BMP280 |
| Reset | `rst_gpio = -1` (sem pino dedicado); reset por comando (`esp_lcd_panel_reset`/init) |
| Driver | `esp_lcd` (novo painel I2C). **Sem dependência de `driver` legado** |
| I2C | Reutiliza o bus `i2c_master` criado no `CompositionRoot` (`i2c_bus` passado em config); **não criar/remover device/bus em runtime** |
| Buffer | `std::vector<uint8_t>` de ~1 KB no init (aceito na v1, risco conhecido §10) |
| Float | Não usado |
| Erros | `esp_err_t` |
| Namespace | Manter sem namespace global como no origem (preserva API do porte); não renomear símbolos nesta etapa |
| Host (Linux) | `__has_include("esp_lcd_panel_io.h")` desliga caminho `esp_lcd`; init/flush/power viram no-op/dummy seguro para teste |
| Mocks | `include/mocks/mock_hal_display.hpp` (GMock) exportável; `MockGraphicsContext` opcional (avaliar na etapa de `thermometer_ui`) |
| Logging | `ESP_LOG*` com TAG estático (`printf` só em host tests, mas aqui é código de componente) |

## 4. Ajustes obrigatórios para IDF v6.0.2 / ESP32-C3

| Problema (origem) | Ajuste no porte |
| :--- | :--- |
| `CMakeLists.txt` requer `driver` no target | Remover `driver`. Requerer `esp_lcd`; adicionar `esp_driver_i2c` apenas se o build reclamar do include `driver/i2c_master.h` (o header é provido por `esp_driver_i2c` no IDF 5+/6.x) |
| `esp_lcd` no ESP32-C3 | Validar no build do target; confirmar deps que o `esp_lcd` puxa no C3 (`esp_hal_lcd`, `esp_driver_spi`, `esp_driver_parlio` podem ser transitivas) — não adicionar desnecessariamente |
| Designated initializer C++ em `hal_display_ssd1306.cpp` (`esp_lcd_panel_ssd1306_config_t ssd1306_config = { .height = ... }`) | Substituir por atribuição campo a campo (`esp_lcd_panel_ssd1306_config_t ssd1306_config{}; ssd1306_config.height = ...;`) |
| `include "driver/i2c_master.h"` no header sob guarda | Manter sob `#if HAL_DISPLAY_SSD1306_HAS_ESP_LCD`; confirmar que compila com o componente `esp_driver_i2c` no v6.0.2. Não expor headers de driver fora da guarda |
| `config_input`/tipos GPIO não usados aqui | N/A (display_gfx não usa GPIO HAL) |
| Duplicação de includes em `framebuffer_graphics_context.cpp` (`<cstddef>`, `<cstdint>` repetidos) | Limpar no porte |
| Mock em `host_test/common/` | Mover/duplicar como `include/mocks/mock_hal_display.hpp` (padrão do projeto) |

## 5. Estrutura de arquivos

```text
components/display_gfx/
├── CMakeLists.txt
├── include/
│   ├── hal_display_ssd1306.hpp
│   ├── framebuffer_graphics_context.hpp
│   ├── interfaces/
│   │   ├── i_hal_display.hpp
│   │   └── i_graphics_context.hpp
│   ├── mocks/
│   │   └── mock_hal_display.hpp
│   └── fonts/
│       ├── font_def.hpp
│       ├── font5x7.hpp
│       ├── font8x12.hpp
│       └── font14x22_num.hpp
└── src/
    ├── hal_display_ssd1306.cpp
    └── framebuffer_graphics_context.cpp
```

## 6. Contrato público (resumo)

```cpp
// IHalDisplay (include/interfaces/i_hal_display.hpp)
class IHalDisplay {
public:
    virtual ~IHalDisplay() = default;
    virtual esp_err_t init() = 0;
    virtual esp_err_t flush_buffer(const uint8_t* buffer, size_t size) = 0;
    virtual esp_err_t set_brightness(uint8_t level) = 0;
    virtual esp_err_t set_power(bool enabled) = 0;
    virtual bool supports_touch() const { return false; }
    virtual bool supports_backlight() const { return true; }
};
```

```cpp
// Ssd1306Config (include/hal_display_ssd1306.hpp)
struct Ssd1306Config {
    void* i2c_bus = nullptr;    // i2c_master_bus_handle_t (opaco no header)
    uint8_t i2c_address = 0x3C;
    uint16_t width = 128;
    uint16_t height = 64;
    int rst_gpio = -1;          // sem reset dedicado
    uint32_t i2c_clk_speed_hz = 400000;
};
```

```cpp
// IGraphicsContext (include/interfaces/i_graphics_context.hpp) — mantém API do origem:
// get_width/get_height, set/get_font, set/get_pixel, draw_hline/draw_vline,
// clear, flush, set/get_rotation, draw/fill_rect(+centered), draw_char,
// draw_string(+centered/get_string_width), draw_bitmap, draw_circle.
```

Notas de contrato:
- `flush_buffer` recebe o buffer de página SSD1306 (1 bit/pixel, páginas verticais de 8 px).
- `HalDisplaySsd1306::init()` valida `i2c_bus != nullptr`, cria `panel_io` I2C + painel SSD1306,
  reseta, inicializa e liga o display. No Linux (sem `esp_lcd`) retorna `ESP_OK` e marca inicializado.
- `FramebufferGraphicsContext` mapeia coordenadas lógicas -> físicas conforme `Rotation`.

## 7. CMake proposto

```cmake
set(srcs
    "src/framebuffer_graphics_context.cpp"
    "src/hal_display_ssd1306.cpp")

if(IDF_TARGET STREQUAL "linux")
    idf_component_register(
        SRCS ${srcs}
        INCLUDE_DIRS "include" "include/interfaces" "include/fonts" "include/mocks")
else()
    idf_component_register(
        SRCS ${srcs}
        INCLUDE_DIRS "include" "include/interfaces" "include/fonts" "include/mocks"
        REQUIRES esp_lcd)
        # Se o include driver/i2c_master.h falhar no v6.0.2, acrescentar esp_driver_i2c.
endif()

if(IDF_TARGET STREQUAL "linux")
    target_compile_options(${COMPONENT_LIB} PUBLIC --coverage)
    target_link_options(${COMPONENT_LIB} PUBLIC --coverage)
endif()
```

## 8. Estratégia de testes

### 8.1 Host (Linux IDF target, gtest) — portar para `host_test/test_thermometer/main/`

Portar os casos existentes (mantendo semântica):

- `test_framebuffer_graphics_context.cpp` (do origem): inicialização, set/get pixel, hline/vline,
  rect/fill/centered, clear, flush delega para `MockHalDisplay`, rotação, fonte/width,
  draw_char/string/invert/centered, bitmap. **Ajustar include do mock** para
  `mocks/mock_hal_display.hpp`.
- `test_hal_display_ssd1306.cpp` (do origem): dummy host (`init` OK, `flush_buffer` antes/depois,
  `set_power`, capacidades).
- `test_display_gfx_interfaces.cpp` (equivalente ao `test_interfaces.cpp` do origem): defaults
  de `supports_*` e comportamento do mock.

Registro em `host_test/test_thermometer/main/CMakeLists.txt`:
- adicionar os 3 arquivos de teste em `SRCS`;
- adicionar `display_gfx` em `REQUIRES` (e em `EXTRA_COMPONENT_DIRS`/`COMPONENTS` do
  `host_test/test_thermometer/CMakeLists.txt`).

### 8.2 Build target (ESP32-C3)

- Adicionar `display_gfx` em `CMakeLists.txt` raiz (`COMPONENTS`) **quando** for integrar
  (ou em um passo de validação de build dedicado). Para a etapa 6 isolada, validar com
  `idf.py -C host_test/test_thermometer build` (Linux) e `idf.py set-target esp32c3 && idf.py build`
  (raiz) após registrar o componente.
- Confirmar que `esp_lcd` resolve no C3 sem `driver` legado.

### 8.3 Critérios de aceite

- Host: todos os testes existentes do display_gfx passam no runner central (`test_thermometer.elf`).
- Target: `idf.py build` (ESP32-C3) compila/linkedita com `display_gfx` presente.
- Sem `driver` em `REQUIRES`; sem designated-initializer C++; sem headers de HW fora da guarda.

## 9. Riscos e mitigação

| Risco | Mitigação |
| :--- | :--- |
| `driver/i2c_master.h` / componente `esp_driver_i2c` no v6.0.2 | Manter include sob guarda; se falhar no target, adicionar `esp_driver_i2c` ao `REQUIRES` |
| `esp_lcd` no C3 puxar deps inesperadas | Validar build target; deps transitivas são aceitáveis se vierem do próprio `esp_lcd` |
| Designated initializer quebrar build C++ | Atribuição campo a campo em `ssd1306_config` |
| `std::vector` 1 KB no framebuffer | Aceito na v1 (risco conhecido); trocar por buffer estático se medir pressão de heap |
| Buffer/layout incorreto no flush | Portar testes de pixel/buffer existentes; validar no bring-up com OLED real |
| I2C compartilhado BMP280/OLED | Bus único criado no `CompositionRoot`; display só cria device/panel via `esp_lcd`; não remover em runtime |
| API sem namespace colidir no futuro | Fora do escopo do porte; manter compatibilidade agora |

## 10. Passos de implementação (ordem TDD/porte)

1. Criar `components/display_gfx/` com a estrutura da seção 5.
2. Copiar fontes/headers/interfaces do origem; aplicar ajustes da seção 4
   (CMake sem `driver`, initializer C++, limpeza de includes duplicados).
3. Promover `mock_hal_display.hpp` para `include/mocks/` (ajustar include para `interfaces/i_hal_display.hpp`).
4. Portar os 3 testes para `host_test/test_thermometer/main/` adaptando includes/paths.
5. Registrar `display_gfx` no `host_test/test_thermometer/CMakeLists.txt` e no `main/CMakeLists.txt`.
6. Rodar `idf.py -C host_test/test_thermometer build` e executar o `.elf`; corrigir até verde.
7. `clang-format -i` nos arquivos novos/modificados.
8. Validar build target ESP32-C3 (`idf.py build` na raiz, com componente registrado).
9. Atualizar `docs/remaining_work.md` §2 e `docs/architecture.md` status quando concluir.

## 11. Fora de escopo

- `thermometer_ui` (renderers/presenter/controller) — etapa seguinte.
- Integração no `CompositionRoot`/`ThermometerApp`.
- `draw_circle` (stub no origem) — manter stub, não implementar.
- Troca de `std::vector` por buffer estático (só se necessário).
- Submódulo/GitHub Actions do componente.
