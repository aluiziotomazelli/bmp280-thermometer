# Blueprint: componente `bmp280`

## 1. Metadados

| Campo | Valor |
| :--- | :--- |
| Projeto | `bmp280-thermometer` |
| Target | ESP32-C3 |
| ESP-IDF | v6.0.2 (`/home/german/esp/esp-idf-v6.0.2`) |
| Componente | `components/bmp280` |
| Depende de | `components/idf_hals` (`II2cHAL`, `ISysRomHAL`) |
| Status | Blueprint aprovado para TDD |
| Data | 2026-12-08 |

## 2. Objetivo e escopo

Fornecer um driver BMP280 próprio, em C++, host-testável, que:

- Leia chip ID, faça soft reset, leia a calibração e configure o sensor via `II2cHAL`.
- Leia os 6 bytes de dados e devolva temperatura e pressão compensadas em inteiros.
- Propague erros como `esp_err_t`, sem exceções, sem RTTI e sem `float`.
- Exponha mocks exportáveis para os componentes de aplicação.

Fora de escopo nesta etapa:

- Redução de pressão ao nível do mar (será um `PressureReducer` à parte, tópico separado; inteiro na fronteira, com `float` permitido apenas internamente no `.cpp` conforme `docs/architecture.md`).
- Histórico de mín/máx de 24 h (será um `HistoryAggregator` puro, integrado ao app).
- Display, botão e orquestração de tasks.

## 3. Decisões travadas

| Decisão | Escolha |
| :--- | :--- |
| Driver próprio vs Bosch | Próprio. O `BMP280_driver` da Bosch é usado apenas como oráculo de teste |
| Comunicação | I2C via `II2cHAL`; bus e device handle pertencem à composition root |
| Unidades | Temperatura `int32_t` em 0.01 °C; pressão `int32_t` em Pa |
| Compensação | Algoritmo inteiro do datasheet (32 bits para temperatura, 64 bits para pressão) |
| Calibração | 24 bytes de `0x88` a `0x9F` (sem umidade) |
| Execução | Sem task própria; o app chama `read()` na cadência configurada |
| Task do app | Uma única task cooperativa de 20 ms (decisão do app) |
| Botão | Polling com FSM (sem ISR), padrão do `smart-farm-hub` |

## 4. Estrutura de arquivos

```text
components/bmp280/
├── CMakeLists.txt
├── README.md
├── include/
│   ├── bmp280_register_map.hpp
│   ├── bmp280_types.hpp
│   ├── bmp280_calibration.hpp
│   ├── bmp280_compensator.hpp
│   ├── bmp280_sensor.hpp
│   ├── interfaces/
│   │   └── i_bmp280_sensor.hpp
│   └── mocks/
│       └── mock_bmp280_sensor.hpp
└── src/
    ├── bmp280_calibration.cpp
    ├── bmp280_compensator.cpp
    └── bmp280_sensor.cpp
```

Orçamento: nenhum arquivo acima de 300 linhas; funções entre 20 e 30 linhas.

## 5. Mapa de registradores

```cpp
// include/bmp280_register_map.hpp
#pragma once

#include <cstddef>
#include <cstdint>

namespace bmp280::reg {

constexpr uint8_t CHIP_ID = 0xD0;
constexpr uint8_t RESET = 0xE0;
constexpr uint8_t STATUS = 0xF3;
constexpr uint8_t CTRL_MEAS = 0xF4;
constexpr uint8_t CONFIG = 0xF5;
constexpr uint8_t DATA = 0xF7;
constexpr uint8_t CALIBRATION = 0x88;

constexpr uint8_t RESET_CMD = 0xB6;

constexpr uint8_t CHIP_ID_BMP280_1 = 0x56;
constexpr uint8_t CHIP_ID_BMP280_2 = 0x57;
constexpr uint8_t CHIP_ID_BMP280_3 = 0x58;

constexpr size_t CALIBRATION_LENGTH = 24;
constexpr size_t RAW_DATA_LENGTH = 6;

} // namespace bmp280::reg
```

Aceitar os três chip IDs (`0x56`, `0x57`, `0x58`) é o que o driver da Bosch faz. Rejeitar `0x60` (BME280) evita interpretar errado a calibração de umidade em `0xA1`.

Leitura dos 6 bytes de dados (`0xF7`):

```text
byte[0] press_msb   byte[1] press_lsb   byte[2] press_xlsb
byte[3] temp_msb    byte[4] temp_lsb    byte[5] temp_xlsb

adc_pressure   = (byte[0] << 12) | (byte[1] << 4) | (byte[2] >> 4);
adc_temperature = (byte[3] << 12) | (byte[4] << 4) | (byte[5] >> 4);
```

## 6. Tipos e configuração

```cpp
// include/bmp280_types.hpp
#pragma once

#include <cstdint>

namespace bmp280 {

enum class Bmp280Oversampling : uint8_t {
    SKIP = 0,
    X1 = 1,
    X2 = 2,
    X4 = 3,
    X8 = 4,
    X16 = 5,
};

enum class Bmp280Filter : uint8_t {
    OFF = 0,
    X2 = 1,
    X4 = 2,
    X8 = 3,
    X16 = 4,
};

enum class Bmp280Standby : uint8_t {
    MS_0_5 = 0,
    MS_62_5 = 1,
    MS_125 = 2,
    MS_250 = 3,
    MS_500 = 4,
    MS_1000 = 5,
    MS_2000 = 6,
    MS_4000 = 7,
};

enum class Bmp280PowerMode : uint8_t {
    SLEEP = 0,
    FORCED = 1,
    NORMAL = 3,
};

struct Bmp280Config {
    uint16_t i2c_address{0x76};
    Bmp280Oversampling temperature_oversampling{Bmp280Oversampling::X2};
    Bmp280Oversampling pressure_oversampling{Bmp280Oversampling::X16};
    Bmp280Filter filter{Bmp280Filter::X4};
    Bmp280Standby standby{Bmp280Standby::MS_1000};
    Bmp280PowerMode mode{Bmp280PowerMode::NORMAL};
    int xfer_timeout_ms{100};
    uint32_t reset_delay_us{2000};
};

struct Bmp280RawSample {
    int32_t adc_temperature{0};
    int32_t adc_pressure{0};
};

struct Bmp280Sample {
    int32_t temperature_centi_c{0};
    int32_t pressure_pa{0};
};

} // namespace bmp280
```

Observação: `i2c_address` é informativo/log; a transação usa o device handle já criado com o endereço correto. O endereço físico é `0x76` (SDO em GND) ou `0x77` (SDO em VDDIO).

## 7. Calibração

```cpp
// include/bmp280_calibration.hpp
#pragma once

#include <cstddef>
#include <cstdint>

#include "esp_err.h"

namespace bmp280 {

struct Bmp280Calibration {
    uint16_t dig_t1{0};
    int16_t dig_t2{0};
    int16_t dig_t3{0};
    uint16_t dig_p1{0};
    int16_t dig_p2{0};
    int16_t dig_p3{0};
    int16_t dig_p4{0};
    int16_t dig_p5{0};
    int16_t dig_p6{0};
    int16_t dig_p7{0};
    int16_t dig_p8{0};
    int16_t dig_p9{0};

    static esp_err_t parse(const uint8_t* data, size_t length, Bmp280Calibration& out);
    bool is_valid() const;
};

} // namespace bmp280
```

Parse (little-endian, pares LSB/MSB a partir de `0x88`):

```text
dig_t1 = (uint16_t)(b[1]  << 8 | b[0]);
dig_t2 = (int16_t)( b[3]  << 8 | b[2]);
dig_t3 = (int16_t)( b[5]  << 8 | b[4]);
dig_p1 = (uint16_t)(b[7]  << 8 | b[6]);
dig_p2 = (int16_t)( b[9]  << 8 | b[8]);
dig_p3 = (int16_t)( b[11] << 8 | b[10]);
dig_p4 = (int16_t)( b[13] << 8 | b[12]);
dig_p5 = (int16_t)( b[15] << 8 | b[14]);
dig_p6 = (int16_t)( b[17] << 8 | b[16]);
dig_p7 = (int16_t)( b[19] << 8 | b[18]);
dig_p8 = (int16_t)( b[21] << 8 | b[20]);
dig_p9 = (int16_t)( b[23] << 8 | b[22]);
```

Regras:

- `length < 24` retorna `ESP_ERR_INVALID_SIZE` e não escreve `out`.
- `is_valid()` exige `dig_p1 != 0` (evita divisão por zero na pressão).
- Não há validação de faixa dos coeficientes; o datasheet não garante limites úteis.

## 8. Compensação inteira

```cpp
// include/bmp280_compensator.hpp
#pragma once

#include <cstdint>

#include "bmp280_calibration.hpp"

namespace bmp280 {

class Bmp280Compensator {
public:
    static int32_t temperature_centi_c(
        int32_t adc_temperature,
        const Bmp280Calibration& calibration,
        int32_t& t_fine);

    static uint32_t pressure_q24_8_pa(
        int32_t adc_pressure,
        const Bmp280Calibration& calibration,
        int32_t t_fine);

    static int32_t q24_8_to_pa(uint32_t pressure_q24_8);
};

} // namespace bmp280
```

Temperatura (0.01 °C, `t_fine` de saída):

```text
var1 = ((((adc_t >> 3) - ((int32_t)dig_t1 << 1))) * ((int32_t)dig_t2)) >> 11;
var2 = (((((adc_t >> 4) - ((int32_t)dig_t1)) *
          ((adc_t >> 4) - ((int32_t)dig_t1))) >> 12) *
        ((int32_t)dig_t3)) >> 14;
t_fine = var1 + var2;
temperature_centi_c = (t_fine * 5 + 128) >> 8;
```

Pressão (Q24.8 Pa, intermediários em 64 bits):

```text
var1 = ((int64_t)t_fine) - 128000;
var2 = var1 * var1 * (int64_t)dig_p6;
var2 = var2 + ((var1 * (int64_t)dig_p5) << 17);
var2 = var2 + (((int64_t)dig_p4) << 35);
var1 = ((var1 * var1 * (int64_t)dig_p3) >> 8) + ((var1 * (int64_t)dig_p2) << 12);
var1 = (((((int64_t)1) << 47) + var1) * ((int64_t)dig_p1)) >> 33;

if (var1 == 0) {
    return 0; // guarda de divisão por zero
}

p = 1048576 - adc_pressure;
p = (((p << 31) - var2) * 3125) / var1;
var1 = (((int64_t)dig_p9) * (p >> 13) * (p >> 13)) >> 25;
var2 = (((int64_t)dig_p8) * p) >> 19;
p = ((p + var1 + var2) >> 8) + (((int64_t)dig_p7) << 4);
return (uint32_t)p; // Q24.8
```

Conversão: `q24_8_to_pa(q) = (int32_t)(q >> 8)`.

Atenção: o algoritmo depende de shift aritmético à direita para valores negativos. Compilamos com GCC no ESP-IDF, onde isso é aritmético. Documentar essa premissa no `.cpp`.

### Vetor golden do datasheet

Coeficientes:

```text
dig_t1=27504  dig_t2=26435  dig_t3=-1000
dig_p1=36477  dig_p2=-10685 dig_p3=3024 dig_p4=2855
dig_p5=140    dig_p6=-7     dig_p7=15500 dig_p8=-14600 dig_p9=6000
```

Bytes de calibração (`0x88..0x9F`):

```text
0x70, 0x6B, 0x43, 0x67, 0x18, 0xFC, 0x7D, 0x8E,
0x43, 0xD6, 0xD0, 0x0B, 0x27, 0x0B, 0x8C, 0x00,
0xF9, 0xFF, 0x8C, 0x3C, 0xF8, 0xC6, 0x70, 0x17
```

Entradas e saídas esperadas (caminho inteiro):

| Entrada | Saída |
| :--- | :--- |
| `adc_temperature = 519888` | `t_fine = 128422`, `temperature_centi_c = 2508` (25.08 °C) |
| `adc_pressure = 415148` | `pressure_q24_8_pa = 25767233`, `pressure_pa = 100653` |

O exemplo em ponto flutuante do datasheet resulta em ~100653.3 Pa; o caminho inteiro que implementamos resulta em 100653 Pa. Os testes devem afirmar o valor inteiro.

## 9. Interface e implementação do sensor

```cpp
// include/interfaces/i_bmp280_sensor.hpp
#pragma once

#include "bmp280_types.hpp"
#include "esp_err.h"

namespace bmp280 {

class IBmp280Sensor {
public:
    virtual ~IBmp280Sensor() = default;

    virtual esp_err_t init() = 0;
    virtual esp_err_t read(Bmp280Sample& out) = 0;
};

} // namespace bmp280
```

```cpp
// include/bmp280_sensor.hpp
#pragma once

#include "bmp280_calibration.hpp"
#include "bmp280_types.hpp"
#include "interfaces/i_bmp280_sensor.hpp"
#include "interfaces/i_hal_i2c.hpp"
#include "interfaces/i_hal_sys_rom.hpp"

namespace bmp280 {

class Bmp280Sensor : public IBmp280Sensor {
public:
    Bmp280Sensor(
        idf_hals::II2cHAL& i2c,
        idf_hals::ISysRomHAL& delay,
        i2c_master_dev_handle_t device,
        Bmp280Config config = Bmp280Config{});

    esp_err_t init() override;
    esp_err_t read(Bmp280Sample& out) override;

private:
    esp_err_t read_chip_id(uint8_t& chip_id);
    esp_err_t soft_reset();
    esp_err_t read_calibration();
    esp_err_t configure();
    esp_err_t read_raw(Bmp280RawSample& raw);

    esp_err_t read_registers(uint8_t reg, uint8_t* data, size_t length);
    esp_err_t write_register(uint8_t reg, uint8_t value);

    idf_hals::II2cHAL& i2c_;
    idf_hals::ISysRomHAL& delay_;
    i2c_master_dev_handle_t device_;
    Bmp280Config config_;
    Bmp280Calibration calibration_;
    bool initialized_{false};
};

} // namespace bmp280
```

### Sequência de `init()`

1. `read_chip_id(id)`; em erro de I2C, propagar.
2. Se `id` não for `0x56`, `0x57` ou `0x58`, retornar `ESP_ERR_INVALID_RESPONSE`.
3. `soft_reset()`: `write_register(0xE0, 0xB6)`; em erro, propagar.
4. `delay_.delay_us(config_.reset_delay_us)` (2000 us).
5. `read_calibration()`: ler 24 bytes de `0x88` e chamar `Bmp280Calibration::parse`.
6. Se a calibração for inválida (`dig_p1 == 0`), retornar `ESP_ERR_INVALID_STATE`.
7. `configure()`: escrever `CONFIG` (`0xF5`) e depois `CTRL_MEAS` (`0xF4`).
8. Marcar `initialized_ = true`; retornar `ESP_OK`.

Composição dos bytes de configuração:

```text
config    = ((uint8_t)standby << 5) | ((uint8_t)filter << 2);
ctrl_meas = ((uint8_t)osrs_t << 5) | ((uint8_t)osrs_p << 2) | (uint8_t)mode;
```

Escrever `CONFIG` antes de `CTRL_MEAS`; o modo normal inicia a medição no último write.

### Sequência de `read()`

1. Se `!initialized_`, retornar `ESP_ERR_INVALID_STATE`.
2. `read_raw(raw)`: ler 6 bytes de `0xF7`.
3. Desmontar `adc_temperature` e `adc_pressure`.
4. `t_fine` via `temperature_centi_c`; pressão via `pressure_q24_8_pa` e `q24_8_to_pa`.
5. Preencher `out` e retornar `ESP_OK`.

### Helpers de I2C

```text
read_registers(reg, data, length):
    i2c_.master_transmit_receive(device_, &reg, 1, data, length, timeout)

write_register(reg, value):
    uint8_t buffer[2] = {reg, value};
    i2c_.master_transmit(device_, buffer, 2, timeout)
```

### Mapa de erros

| Condição | Retorno |
| :--- | :--- |
| Timeout de I2C | `ESP_ERR_TIMEOUT` |
| NACK ou erro do driver | propagado do `II2cHAL` |
| Chip ID desconhecido | `ESP_ERR_INVALID_RESPONSE` |
| Buffer de calibração curto | `ESP_ERR_INVALID_SIZE` |
| `dig_p1 == 0` | `ESP_ERR_INVALID_STATE` |
| `read()` antes de `init()` | `ESP_ERR_INVALID_STATE` |

## 10. Mock exportável

```cpp
// include/mocks/mock_bmp280_sensor.hpp
#pragma once

#include "gmock/gmock.h"
#include "interfaces/i_bmp280_sensor.hpp"

namespace bmp280 {

class MockBmp280Sensor : public IBmp280Sensor {
public:
    MOCK_METHOD(esp_err_t, init, (), (override));
    MOCK_METHOD(esp_err_t, read, (Bmp280Sample& out), (override));
};

} // namespace bmp280
```

O arquivo de mock inclui `gmock`, portanto não deve ser incluído por código de produção. Ele fica em `include/mocks` e só é consumido por `host_test`.

## 11. Ownership e composition root

- A composition root (futuro `main/composition_root.cpp`) cria o barramento I2C com `new_master_bus`.
- Cria dois device handles no mesmo barramento: BMP280 e SSD1306.
- Injeta o device handle do BMP280 no `Bmp280Sensor`; o sensor nunca chama `new_master_bus`, `del_master_bus` nem `master_bus_add_device`.
- O endereço do BMP280 (`0x76`/`0x77`) é resolvido no device handle; `Bmp280Config::i2c_address` serve para log/configuração.
- O sensor não é dono do barramento nem do device handle.

## 12. Estratégia de testes

### 12.1 `test_bmp280_calibration.cpp` (Type 1, puro)

- `ParseKnownVector`: os 24 bytes do vetor do datasheet produzem todos os coeficientes, incluindo os negativos.
- `ParseRejectsShortBuffer`: `length < 24` retorna `ESP_ERR_INVALID_SIZE`.
- `RejectsZeroP1`: `is_valid()` falso quando `dig_p1 == 0`.
- `AcceptsNonZeroP1`: `is_valid()` verdadeiro no vetor do datasheet.

### 12.2 `test_bmp280_compensator.cpp` (Type 1, puro)

- `DatasheetTemperature`: `adc_t=519888` retorna `t_fine=128422` e `2508`.
- `DatasheetPressure`: `adc_p=415148` e `t_fine=128422` retornam `25767233`; `q24_8_to_pa` retorna `100653`.
- `PressureGuardZeroP1`: com `dig_p1=0`, a pressão retorna `0` sem divisão por zero.
- `NegativeTemperature`: capturar um segundo vetor com `adc_t` baixo e validar temperatura negativa em 0.01 °C.
- Opcional: teste diferencial contra o driver da Bosch (seção 15).

### 12.3 `test_bmp280_sensor.cpp` (Type 1, com mocks)

Fixtures:

```cpp
bmp280::MockBmp280Sensor mock_sensor;                 // para o app
idf_hals::MockI2cHAL i2c;                             // para o driver
idf_hals::MockSysRomHAL delay;                        // para o reset
i2c_master_dev_handle_t device = reinterpret_cast<i2c_master_dev_handle_t>(0x1);
```

Casos com `MockI2cHAL` + `MockSysRomHAL` e `InSequence`:

- `InitHappyPath`: `transmit_receive` do chip ID retorna `0x58`; `transmit` do reset `0xE0/0xB6`; `delay_us(2000)`; `transmit_receive` da calibração; `transmit` de `CONFIG` e `CTRL_MEAS` com os valores esperados.
- `InitRejectsUnknownChipId`: ID `0x60` retorna `ESP_ERR_INVALID_RESPONSE` e `soft_reset` não é chamado.
- `InitPropagatesI2cError`: leitura do chip ID retorna `ESP_ERR_TIMEOUT`; `init()` propaga.
- `InitRejectsZeroP1`: calibração com `dig_p1=0` retorna `ESP_ERR_INVALID_STATE` e não configura.
- `ReadBeforeInitFails`: `read()` retorna `ESP_ERR_INVALID_STATE` sem tocar no I2C.
- `ReadHappyPath`: 6 bytes de dados retornam o `Bmp280Sample` esperado.
- `ReadPropagatesTimeout`: leitura de `0xF7` retorna `ESP_ERR_TIMEOUT`.
- `VerifyRegisterWrites`: usar `ElementsAre(...)` para conferir `{reg, value}` exatos.

Matchers úteis:

```cpp
using ::testing::_;
using ::testing::DoAll;
using ::testing::ElementsAre;
using ::testing::Pointee;
using ::testing::Return;
using ::testing::SetArrayArgument;
```

Para preencher um buffer de leitura:

```cpp
EXPECT_CALL(i2c, master_transmit_receive(device, Pointee(bmp280::reg::CHIP_ID), 1, _, 1, 100))
    .WillOnce(DoAll(SetArrayArgument<3>(chip_id_bytes, chip_id_bytes + 1), Return(ESP_OK)));
```

## 13. Ordem de implementação TDD

Cada passo segue RED (teste falhando) -> GREEN (mínimo para passar) -> REFACTOR.

1. Criar `bmp280_register_map.hpp` e `bmp280_types.hpp` (sem teste, apenas compilação).
2. `Bmp280Calibration::parse` e `is_valid` com `test_bmp280_calibration.cpp`.
3. `Bmp280Compensator::temperature_centi_c` com o vetor do datasheet.
4. `Bmp280Compensator::pressure_q24_8_pa` e `q24_8_to_pa` com o vetor do datasheet e a guarda de `dig_p1`.
5. Criar `IBmp280Sensor` e `MockBmp280Sensor`.
6. `Bmp280Sensor::init` caminho feliz com `MockI2cHAL` + `MockSysRomHAL`.
7. `Bmp280Sensor::init` caminhos de erro (chip ID, I2C, `dig_p1`).
8. `Bmp280Sensor::read` caminho feliz e erros (antes de init, timeout).
9. Refatorar para guard clauses, extrair helpers e rodar `clang-format -i`.
10. Opcional: teste diferencial contra a Bosch.
11. Integrar ao app: `ThermometerApp` recebe `IBmp280Sensor&` e `SamplingConfig`.

## 14. Integração com o app e CMake

### 14.1 Cadência (app, não driver)

```cpp
struct SamplingConfig {
    uint32_t sample_period_ms{5000};
};
```

As capacidades dos anéis de histórico não pertencem ao driver nem ao `SamplingConfig`; elas ficam no `HistoryAggregator` (ver `docs/history_blueprint.md`).

O driver é agnóstico à taxa: `ThermometerApp::run_once(now_ms)` decide quando chamar `read()`. O loop da única task roda a cada 20 ms; a amostragem usa `now_ms - last_sample_ms >= sample_period_ms`.

### 14.2 `components/bmp280/CMakeLists.txt`

```cmake
idf_component_register(
    SRCS
        "src/bmp280_calibration.cpp"
        "src/bmp280_compensator.cpp"
        "src/bmp280_sensor.cpp"
    INCLUDE_DIRS
        "include"
        "include/interfaces"
        "include/mocks"
    REQUIRES
        idf_hals
)
```

No arquivo real, os caminhos de `src/` são relativos à raiz do componente.

### 14.3 Host test `host_test/test_thermometer/CMakeLists.txt`

Adicionar o componente à descoberta:

```cmake
list(APPEND EXTRA_COMPONENT_DIRS
    "../gtest"
    "../../components/idf_hals"
    "../../components/bmp280"
)

set(COMPONENTS
    "main"
    "gtest"
    "idf_hals"
    "bmp280"
)
```

### 14.4 Host test `host_test/test_thermometer/main/CMakeLists.txt`

Adicionar os testes e a dependência:

```cmake
idf_component_register(
    SRCS
        "main.cpp"
        "test_build_smoke.cpp"
        "test_hal_timer.cpp"
        "test_hal_sys_rom.cpp"
        "test_hal_freertos.cpp"
        "test_hal_i2c.cpp"
        "test_hal_gpio.cpp"
        "test_bmp280_calibration.cpp"
        "test_bmp280_compensator.cpp"
        "test_bmp280_sensor.cpp"
    INCLUDE_DIRS
        "."
    REQUIRES
        gtest
        idf_hals
        bmp280
        WHOLE_ARCHIVE
)
```

### 14.5 Build e execução

```bash
source /home/german/esp/esp-idf-v6.0.2/export.sh
idf.py -C host_test/test_thermometer build
./host_test/test_thermometer/build/test_thermometer.elf
```

Validação no target:

```bash
source /home/german/esp/esp-idf-v6.0.2/export.sh
idf.py set-target esp32c3
idf.py build
```

## 15. Oráculo Bosch (opcional, fase 2)

Objetivo: validar a implementação inteira contra o `bmp280.c` oficial sem colocá-lo em produção.

Abordagem:

1. Copiar `bmp280.c` e `bmp280.h` da Bosch para `host_test/test_thermometer/third_party/bosch_bmp280/` (apenas no host test).
2. Manter a licença BSD-3 e o aviso de copyright.
3. Implementar um barramento falso que devolve os 24 bytes de calibração do vetor e um `delay_ms` no-op.
4. Chamar `bmp280_init` para popular a calibração interna e então `bmp280_compensate_T_int32` / `bmp280_compensate_P_int64` para uma grade de `adc_t`/`adc_p`.
5. Comparar com `Bmp280Compensator`; tolerar diferença de 1 LSB apenas se documentada.

Risco: o driver da Bosch usa estado global/estático. O barramento falso deve ser determinístico e o teste deve ser executado em um único processo, sem paralelismo.

## 16. Riscos e atenções

| Risco | Mitigação |
| :--- | :--- |
| Chip ID varia (`0x56/0x57/0x58`) | Aceitar os três; rejeitar `0x60` (BME280) |
| Calibração BME280 vs BMP280 | Ler exatamente 24 bytes de `0x88`; nunca tocar `0xA1` |
| Endereço `0x76` vs `0x77` | Device handle criado pela composition root; default `0x76` |
| Shift aritmético negativo | Documentar premissa GCC; testes com temperatura negativa |
| `dig_p1 == 0` | `is_valid()` e guarda na compensação |
| `t_fine` não recalculado | Sempre chamar temperatura antes da pressão |
| Overflow | Temperatura em 32 bits; pressão em 64 bits |
| Barramento compartilhado com OLED | Driver I2C do IDF serializa; não criar/remover devices em runtime |
| Sem float | Unidades inteiras; formatação por divisão inteira |
| Arquivos grandes | Limite de 300 linhas; extrair helpers |
| Leitura inválida/sentinel (adendo, pendente) | Rejeitar ADC bruto `0x80000` (temperatura/pressão, valor inválido/não medido) e considerar clamp de faixa física plausível (ex.: -40,00..85,00 °C, 300..1100 hPa) antes de aceitar a amostra. Falhas de I2C já retornam erro e são descartadas; o caminho é inteiro (sem NaN), mas um valor corrompido aceito como leitura válida pode contaminar o histórico (ex.: mínimo espúrio). Não implementar agora. |

## 17. Definition of Done

- [ ] `test_bmp280_calibration`, `test_bmp280_compensator` e `test_bmp280_sensor` verdes no host.
- [ ] Vetor golden do datasheet afirmado nos testes.
- [ ] `clang-format --dry-run --Werror` limpo em todos os arquivos novos.
- [ ] Nenhum arquivo acima de 300 linhas.
- [ ] Sem `float`, sem exceções, sem RTTI, sem headers de hardware na interface.
- [ ] `idf.py build` para `esp32c3` compila e linka o componente.
- [ ] Mock exportável disponível para o app.
- [ ] (Opcional) teste diferencial contra a Bosch verde.

## 18. Deltas em relação a `docs/architecture.md`

O blueprint mantém a intenção do documento original, mas registra ajustes que devem ser refletidos nele depois:

- Componente real chama-se `idf_hals`, não `hal`.
- HAL usa `II2cHAL` com 8 métodos e `IGpioHAL` com 3 métodos.
- Driver BMP280 é próprio; a Bosch é apenas oráculo de teste.
- Amostragem é configurável (`SamplingConfig`), desacoplada do bucket de histórico.
- Histórico de 24 h será agregado em buckets de 1 min, não em amostras cruas.
- Botão é polling com FSM, sem ISR.
- Host tests vivem em um único projeto `host_test/test_thermometer`.
