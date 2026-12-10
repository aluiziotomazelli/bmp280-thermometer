# Blueprint — `PressureReducer` (pressão ao nível do mar)

## 1. Objetivo

Fornecer uma classe pura e pequena para converter pressão de estação (medida pelo BMP280)
em pressão ao nível do mar (QNH aproximado por fórmula barométrica padrão), para **exibição**.

A classe **não** lê sensor, não acessa NVS, não conhece UI e não toca histórico.

## 2. Decisões fixadas

| Item | Decisão |
| :--- | :--- |
| Classe | `PressureReducer` (classe à parte, pura, sem HAL/RTOS/NVS) |
| Local | `components/thermometer_app/include/pressure_reducer.hpp` + `components/thermometer_app/src/pressure_reducer.cpp` |
| Float | Inteiros em todo o domínio/histórico/NVS/formatação. Exceção isolada: `PressureReducer` pode usar `float` **apenas internamente no `.cpp`**; fronteira de entrada/saída é inteira (`int32_t` Pa) com validação de finitude/faixa |
| Altitude | Configurável em metros (`int32_t`), não hardcoded. A classe mantém a altitude como estado de configuração (`set_altitude_m` / `altitude_m`) |
| Persistência da altitude | Fora da classe. UI/app altera via `set_altitude_m()`; carregamento/salvamento em NVS (quando implementado) fica em componente de config/store externo |
| Base armazenada | Histórico/NVS continuam guardando **pressão de estação** (absoluta, medida). O reducer é aplicado **somente para exibição** (decisão de robustez: mudar altitude não invalida/reinterpreta histórico antigo) |
| Erros | `esp_err_t`; sem exceções, sem RTTI |
| Nomenclatura | `PascalCase` classe; `snake_case` métodos/variáveis; `snake_case_` membros privados |

## 3. Contrato público

```cpp
// components/thermometer_app/include/pressure_reducer.hpp
#pragma once

#include <cstdint>

#include "esp_err.h"

namespace thermometer {

class PressureReducer
{
public:
    explicit PressureReducer(int32_t altitude_m = 0);

    esp_err_t set_altitude_m(int32_t altitude_m);
    int32_t altitude_m() const;

    esp_err_t to_sea_level_pa(
        int32_t station_pressure_pa,
        int32_t temperature_centi_c,
        int32_t& out_sea_level_pa) const;

private:
    int32_t altitude_m_{0};
};

} // namespace thermometer
```

Notas:
- O header **não** inclui `<cmath>`/`<cfloat>`.
- `set_altitude_m()` valida a faixa e retorna `ESP_ERR_INVALID_ARG` sem alterar o valor atual em caso inválido.
- `to_sea_level_pa()` não modifica o estado da classe.

## 4. Validação e fórmula

### 4.1 Faixas aceitas (entrada)

| Parâmetro | Faixa | Motivo |
| :--- | :--- | :--- |
| `station_pressure_pa` | 30000..110000 Pa | faixa física do BMP280 (300..1100 hPa) |
| `temperature_centi_c` | -4000..8500 (−40,00..85,00 °C) | faixa operacional do BMP280 |
| `altitude_m` | -500..9000 m | sanidade de configuração (Dead Sea até acima do Everest) |
| `out_sea_level_pa` (resultado) | 30000..120000 Pa | plausibilidade pós-cálculo; rejeita overflow/resultado absurdo |

Entrada fora da faixa => `ESP_ERR_INVALID_ARG` e `out_sea_level_pa` não é alterado.

### 4.2 Fórmula (troposfera ISA, usando temperatura da estação)

Constantes:
- `L = 0.0065f` K/m (lapso térmico troposférico)
- `EXPONENT = 5.25578f` (`g0*M/(R*L)`)
- `KELVIN_OFFSET = 273.15f`

Cálculo (`float` apenas no `.cpp`):

```text
T_k   = (temperature_centi_c / 100.0f) + KELVIN_OFFSET
ratio = (T_k + L * altitude_m) / T_k
P0    = station_pressure_pa * powf(ratio, EXPONENT)
```

Equivalente a `P0 = P * (1 - L*h/(T_k + L*h))^(-EXPONENT)`, usando a temperatura medida na estação.

Guardas:
- `T_k <= 0.0f` => `ESP_ERR_INVALID_ARG`.
- `ratio` não-finito ou <= 0.0f => `ESP_ERR_INVALID_ARG`.
- `P0` não-finito (`!std::isfinite`) => `ESP_ERR_INVALID_ARG`.
- Arredondar para o Pa inteiro mais próximo (`lroundf` ou arredondamento explícito determinístico), validar faixa do resultado e só então escrever `out_sea_level_pa`.

## 5. Fluxo de uso (integração futura)

Fluxo previsto no `ThermometerApp` (não implementar agora):

1. App lê `Bmp280Sample` do sensor (pressão de estação em Pa, temperatura em centi-°C).
2. Se leitura OK, atualiza amostra de estação e alimenta o `HistoryAggregator` com **pressão de estação** (comportamento atual).
3. Para exibição, chama `PressureReducer::to_sea_level_pa(sample.pressure_pa, sample.temperature_centi_c, out)`.
4. Se conversão OK, UI exibe pressão ao nível do mar; se falhar, UI mantém/mostra estado indisponível para o valor derivado (sem contaminar histórico).
5. Alteração de altitude pela UI: UI/app chama `set_altitude_m()`; persistência da altitude é responsabilidade externa (config/NVS).

Consequência explícita: o histórico permanece em base absoluta/estação; a altitude afeta apenas a apresentação.

## 6. Testes (host, TDD)

Arquivo: `host_test/test_thermometer/main/test_pressure_reducer.cpp` (registrar no CMake do test app de host).

Casos mínimos:
- Altitude 0 m => retorna pressão de estação (sem alteração).
- Caso de referência conhecido (ex.: `P=101325 Pa, T=15.00 C, h=0`) => `101325 Pa`.
- Altitude positiva aumenta pressão reduzida; altitude negativa reduz.
- Rejeita pressão fora da faixa.
- Rejeita temperatura fora da faixa.
- Rejeita altitude fora da faixa.
- Não escreve `out` em erro (sentinela preservada).
- Resultado não-finito/implausível => erro.
- Arredondamento para Pa inteiro mais próximo é determinístico.

Sem mocks (classe pura). Sem testes de task/RTOS.

## 7. Passos de implementação (quando for executar)

1. Confirmar/atualizar inconsistência documental: `docs/bmp280_blueprint.md` ainda cita “`PressureReducer` inteiro”; alinhar com a decisão de float interno isolado.
2. RED: criar `test_pressure_reducer.cpp` e registrar no `host_test/test_thermometer/main/CMakeLists.txt`.
3. GREEN: criar header/implementação em `components/thermometer_app/`.
4. Adicionar `src/pressure_reducer.cpp` ao `components/thermometer_app/CMakeLists.txt`.
5. Rodar `idf.py -C host_test/test_thermometer build` e executar o `.elf`.
6. `clang-format -i` nos arquivos novos/modificados.
7. (Depois) integrar no `ThermometerApp`/UI; definir persistência da altitude em store de config separado.

## 8. Riscos e limites

| Risco | Mitigação |
| :--- | :--- |
| Float vazar para domínio/histórico | Float só no `.cpp`; API e estado em `int32_t` |
| `NaN`/`Inf` em cálculo | `std::isfinite` + guarda de faixa antes de retornar |
| Altitude alterada invalidar histórico | Histórico guarda pressão de estação; reducer só na exibição |
| Altitude não persistida após reboot | Persistência em config store/NVS externo (etapa futura) |
| Fórmula aproximada (ISA) | Documentar fórmula/constantes; validar com casos de referência |
| Pressão de estação corrompida (sentinela 0x80000) | Adendo pendente no sensor: rejeitar sentinel/faixa antes do reducer/histórico |
