# Blueprint — Histórico de extremos por período

Status: histórico e NVS implementados com testes de host (69 testes passando). O `ThermometerApp` e o `CompositionRoot` integram amostragem, agregação e persistência; integração de UI/botão e teste on-target pendentes.

## 1. Objetivo

Manter mín/máx de temperatura e pressão para quatro janelas rolantes:

| Período | Granularidade | Anel | Cobertura |
| :--- | :--- | :--- | ---: |
| `LAST_24_H` | 1 minuto | 1440 buckets | 24 h |
| `LAST_7_D` | 1 hora | 168 buckets (do anel de horas) | 7 dias |
| `LAST_30_D` | 1 hora | 720 buckets (do anel de horas) | 30 dias |
| `LAST_365_D` | 1 dia | 365 buckets | 365 dias |

Não há histórico por data (sem calendário, sem fuso horário, sem RTC/SNTP). As janelas são
"os últimos N buckets gravados". O intervalo em que o aparelho ficou desligado não entra no
cálculo: ao reiniciar, o histórico continua a partir do maior índice persistido + 1.

Como `now_us` reinicia a cada boot, o `HistoryAggregator` mantém um `time_base_us_`. No boot, o
store carrega os anéis e chama `resume_after_restore()`, que fixa a base em
`(maior índice do anel mais fino + 1) * duração`. O primeiro sample após o boot cai no bucket
seguinte ao último persistido; o intervalo desligado não é contado.

Não guardar amostras cruas. Cada bucket guarda apenas mín/máx do intervalo.

## 2. Por que buckets e não mínimo/máximo incremental

Um único par mín/máx global não permite janela rolante: quando o bucket que continha o recorde
expira, não há como saber o próximo valor sem recalcular. Buckets resolvem isso:

1. A cada amostra, atualizar o bucket corrente (mín/máx).
2. Quando o intervalo vira, avançar o ring; o bucket mais antigo é sobrescrito.
3. Para consultar o período, varrer os buckets do anel e fazer `min(dos mins)` / `max(dos maxes)`.

Varrer 1440 buckets custa microssegundos e é muito menos propenso a erro do que manter
mín/máx incremental com expiração. A varredura só acontece quando a UI pede o valor, não a
cada amostra.

## 3. Tipos e memória

```cpp
// components/thermometer_app/include/history_types.hpp
namespace history {

constexpr uint32_t kEmptyIndex = 0xFFFFFFFFu;

struct HistoryBucket {
    int16_t temperature_min_centi_c{0};
    int16_t temperature_max_centi_c{0};
    uint16_t pressure_min_deci_hpa{0};
    uint16_t pressure_max_deci_hpa{0};
    uint32_t index{kEmptyIndex}; // índice absoluto do bucket; kEmptyIndex = vazio
};

static_assert(sizeof(HistoryBucket) == 12, "HistoryBucket deve ter 12 bytes");

enum class HistoryPeriod : uint8_t { LAST_24_H, LAST_7_D, LAST_30_D, LAST_365_D };
enum class HistoryRing : uint8_t { MINUTES, HOURS, DAYS };

struct HistoryExtremes {
    bool valid{false};
    int16_t temperature_min_centi_c{0};
    int16_t temperature_max_centi_c{0};
    uint16_t pressure_min_deci_hpa{0};
    uint16_t pressure_max_deci_hpa{0};
};

} // namespace history
```

Escolha de unidades:

- Temperatura: `int16_t` em 0,01 °C. Faixa física −40,00…85,00 °C cabe com folga.
- Pressão: `uint16_t` em deci-hPa (0,1 hPa). 300,0…1100,0 hPa = 3000…11000, cabe em `uint16_t`.
- Conversão na borda: `temp = clamp(sample.temperature_centi_c, INT16_MIN, INT16_MAX)` e
  `press = clamp(sample.pressure_pa / 10, 0, UINT16_MAX)`.
- `index == kEmptyIndex` marca bucket sem amostra. Não é necessário `sample_count`.

Memória dos anéis:

| Anel | Capacidade | Bytes |
| :--- | ---: | ---: |
| Minutos | 1440 | 17.280 |
| Horas | 720 | 8.640 |
| Dias | 365 | 4.380 |
| **Total** | **2525** | **30.300 B (~29,6 KiB)** |

**Atenção:** `HistoryAggregator` tem ~30 KiB. Ele deve viver em `CompositionRoot` (estático/global)
ou no heap, nunca na stack da tarefa de 4 KiB.

## 4. Algoritmo

### 4.1 `RollingExtremes<N>`

```cpp
template <uint16_t N>
class RollingExtremes {
public:
    explicit RollingExtremes(uint32_t bucket_duration_s);

    // Atualiza o bucket corrente. Se um bucket anterior foi finalizado,
    // copia-o para finalized e retorna true.
    bool add(int32_t temperature_centi_c, int32_t pressure_deci_hpa,
             uint64_t absolute_us, HistoryBucket& finalized);

    // Varre os últimos bucket_count buckets (máximo N).
    bool extremes(uint16_t bucket_count, HistoryExtremes& out) const;

    // Maior índice já visto, ou kEmptyIndex se o anel nunca recebeu amostra.
    uint32_t latest_index() const;

    // Restauração no boot e reconstrução dos anéis grossos.
    void merge(const HistoryBucket& bucket);
    void clear();
    template <typename Fn>
    void for_each_valid(Fn&& fn) const;

private:
    HistoryBucket buckets_[N]{};
    uint64_t bucket_duration_us_{0};
    uint32_t current_index_{0};
    uint16_t head_{0};
    bool started_{false};
};
```

O construtor converte `bucket_duration_s` para `uint64_t` µs; 86.400 s não cabe em `uint32_t` µs.

`add`:

1. `index = (uint32_t)(absolute_us / bucket_duration_us_)`.
2. Se `!started_`: limpar o anel, `current_index_ = index`, `head_ = index % N`, `started_ = true`; não finalizar.
3. Se `index < current_index_`, ignorar (tempo monotônico).
4. Se `index != current_index_`:
   - `delta = index - current_index_`.
   - Se `delta >= N`, limpar o anel e `head_ = index % N`; não finalizar (dados antigos fora da janela).
   - Senão, finalizar o bucket em `head_` se ele não estiver vazio; avançar `head_ = (head_ + delta) % N` e marcar os `delta` slots novos como vazios.
   - `current_index_ = index`.
5. Atualizar `buckets_[head_]`: se vazio, inicializar mín/máx e `index`; senão, aplicar min/max.
6. Retornar `true` se um bucket foi finalizado.

`extremes`:

1. Se `!started_`, retornar `false`.
2. Limitar `bucket_count` a `N`.
3. Percorrer os `bucket_count` slots mais recentes a partir de `head_`, em ordem decrescente.
4. Ignorar `index == kEmptyIndex`, `index > current_index_` ou `current_index_ - index >= bucket_count`.
5. Agregar `min(dos mins)` e `max(dos maxes)`. Retornar `false` se nenhum bucket válido.

`merge`: ignora `index == kEmptyIndex`; calcula `slot = index % N`. Se o slot estiver vazio,
coloca o bucket; se tiver o mesmo índice, mescla mín/máx; se tiver outro índice, mantém o maior
(o menor está fora da janela). Atualiza `current_index_ = max(current_index_, index)`,
`head_ = current_index_ % N` e `started_ = true`. Usado tanto para restaurar da NVS quanto para
reconstruir hora/dia a partir dos anéis finos.

`latest_index`: retorna `current_index_` se `started_`, senão `kEmptyIndex`.

Não há cascade obrigatório: os três anéis recebem a mesma amostra e calculam seus próprios
índices. Isso mantém `RollingExtremes` genérico e testável de forma independente.

### 4.2 `HistoryAggregator`

```cpp
class HistoryAggregator {
public:
    explicit HistoryAggregator(IHistoryStore* store = nullptr);

    void add(int32_t temperature_centi_c, int32_t pressure_deci_hpa, uint64_t now_us);
    bool extremes(HistoryPeriod period, HistoryExtremes& out) const;

    // Usados pelo store no boot.
    void restore(HistoryRing ring, const HistoryBucket& bucket);
    void restore_all_time(const HistoryExtremes& extremes);
    void resume_after_restore();
    void rebuild_coarse_rings();
    bool merge_all_time_from_rings();

private:
    RollingExtremes<1440> minutes_{60};
    RollingExtremes<720> hours_{3600};
    RollingExtremes<365> days_{86400};
    IHistoryStore* store_{nullptr};
    HistoryExtremes all_time_{};
    uint64_t time_base_us_{0};
};
```

Mapeamento:

| Período | Anel | Buckets varridos |
| :--- | :--- | ---: |
| `LAST_24_H` | minutos | 1440 |
| `LAST_7_D` | horas | 168 |
| `LAST_30_D` | horas | 720 |
| `LAST_365_D` | dias | 365 |

`add` calcula `absolute_us = time_base_us_ + now_us` e chama `minutes_.add`, `hours_.add` e
`days_.add` com esse valor. Para cada anel que finalizar um bucket, chama
`store_->save_bucket(ring, slot, finalized)` se `store_ != nullptr`. O slot é
`finalized.index % capacity`. Se `all_time_.valid == false`, inicializa com o sample e
`valid = true`; senão, mescla mín/máx e chama `store_->save_all_time(all_time_)` quando um
recorde muda. Falha de escrita é contabilizada e ignorada na v1; o dado continua em RAM, mas
pode ser perdido no próximo power-cycle.

`resume_after_restore` (após carregar os anéis): fixa `time_base_us_` em
`(latest_index() do anel mais fino + 1) * duração`; se todos estiverem vazios, mantém 0. Ordem
de preferência: minutos, horas, dias.

`rebuild_coarse_rings` (após o boot): percorre os buckets válidos do anel de minutos com
`for_each_valid`. Para cada bucket, calcula `hour_index = minute.index / 60` e faz `merge` de um
`HistoryBucket` com esse índice e os mesmos mín/máx no anel de horas. Repete de horas para dias
com `day_index = hour.index / 24`. Recupera a fração perdida do bucket corrente no momento da
queda de energia.

`merge_all_time_from_rings` (após o rebuild): varre os anéis e mescla os extremos no `all_time_`
restaurado, sem apagar recordes mais antigos que a janela de 365 dias. Retorna `true` se o
all-time mudou.

### 4.3 `IHistoryStore`

```cpp
class IHistoryStore {
public:
    virtual ~IHistoryStore() = default;
    virtual esp_err_t save_bucket(HistoryRing ring, uint16_t slot, const HistoryBucket& bucket) = 0;
    virtual esp_err_t save_all_time(const HistoryExtremes& extremes) = 0;
};
```

`NvsHistoryStore` implementa o contrato com `IHalNvs`; `MockHistoryStore` registra as chamadas
nos testes. O `HistoryAggregator` não conhece NVS.

## 5. Persistência em NVS

### 5.1 Partição

Criar uma partição NVS dedicada no `partitions.csv`:

```csv
# Nome,   Tipo, Subtipo, Offset,   Tamanho
nvs,      data, nvs,     0x9000,   0x4000
otadata,  data, ota,     0xd000,   0x2000
phy_init, data, phy,     0xf000,   0x1000
factory,  app,  factory, 0x10000,  0x300000
hist,     data, nvs,     0x310000, 0x40000   # 256 KiB
```

No `sdkconfig.defaults`:

```text
CONFIG_ESPTOOLPY_FLASHSIZE_4MB=y
CONFIG_PARTITION_TABLE_CUSTOM=y
CONFIG_PARTITION_TABLE_CUSTOM_FILENAME="partitions.csv"
```

A tabela assume flash de 4 MB; ajustar se o módulo tiver 2 MB.

O `HalNvs` inicializa a partição `"hist"`. O namespace é `"hist"`.

Por que 256 KiB: são 2525 chaves pequenas (~30 KiB de payload) e a NVS precisa de espaço livre
para garbage collection. A partição padrão de 16-24 KiB não cabe.

### 5.2 Chaves e valores

| Chave | Conteúdo | Quantidade |
| :--- | :--- | ---: |
| `m0000`…`m1439` | `HistoryBucket` do anel de minutos | 1440 |
| `h000`…`h719` | `HistoryBucket` do anel de horas | 720 |
| `d000`…`d364` | `HistoryBucket` do anel de dias | 365 |
| `at` | `HistoryExtremes` all-time | 1 |
| `meta` | versão do schema (`uint16_t`) | 1 |

Chaves fixas por slot. O índice absoluto vai dentro do `HistoryBucket`, então o slot pode ser
reutilizado a cada volta do ring sem ambiguidade. `NvsHistoryStore::save_bucket` monta a chave
`m%04u`, `h%03u` ou `d%03u` a partir de `(ring, slot)`.

### 5.3 Escrita incremental (não regravar o anel)

Gravar **um bucket finalizado por vez**:

- 1 gravação/minuto no `m*` (após finalizar o minuto).
- 1 gravação/hora no `h*`.
- 1 gravação/dia no `d*`.
- `at` somente quando um recorde all-time muda.
- `meta` somente na primeira inicialização/upgrade de schema.

Nunca regravar os 30 KiB inteiros a cada minuto. Isso destruiria a flash.

Estimativa de desgaste: ~1440 gravações pequenas/dia. Com payload de 12 B + overhead da NVS
(~30-50 B), dá ~70-90 KiB/dia, ~20 páginas de 4 KiB/dia. Com GC ~2x, fica na casa de
~10-15 mil ciclos de página/ano; uma partição de 256 KiB e flash de 100 mil ciclos dão vários
anos de vida. Se o produto exigir 10+ anos, aumentar a partição reduz o GC.

### 5.4 Restauração no boot

1. `HalNvs::init_partition("hist")`.
2. Ler `meta`. Se ausente ou versão diferente, apagar o namespace, gravar `meta` com a versão
   atual e começar vazio.
3. Iterar o namespace com `for_each`; para chaves `m*`/`h*`/`d*`, ler o blob e chamar
   `aggregator.restore(ring, bucket)`. Ignorar `at` e `meta`.
4. Ler `at` e chamar `aggregator.restore_all_time(...)`.
5. Chamar `aggregator.resume_after_restore()` para fixar o time base.
6. Chamar `aggregator.rebuild_coarse_rings()`; se `aggregator.merge_all_time_from_rings()`
   retornar `true`, persistir `at`.

Iterar ~2525 entradas lê ~256 KiB de flash; na prática fica abaixo de ~100 ms. Não fazer 2525
leituras aleatórias por chave.

### 5.5 Queda de energia

- Buckets finalizados já estão na NVS: perda máxima = bucket corrente (≤1 min).
- Ao reiniciar, `rebuild_coarse_rings` recupera o parcial da hora/dia a partir dos anéis finos.
- Sem RTC, o tempo desligado não é representado. Se isso for inaceitável no futuro, adicionar
  RTC (DS3231 no I2C) ou SNTP; não é necessário para a v1.

## 6. HAL de NVS

Adicionar ao `idf_hals` (não é submódulo; é o mesmo repositório):

```cpp
// components/idf_hals/include/interfaces/i_hal_nvs.hpp
namespace idf_hals {

using NvsEntryVisitor = void (*)(void* ctx, const char* key, const void* data, size_t length);

class IHalNvs {
public:
    virtual ~IHalNvs() = default;
    virtual esp_err_t init_partition(const char* partition) = 0;
    virtual esp_err_t read_blob(const char* ns, const char* key, void* out, size_t& length) = 0;
    virtual esp_err_t write_blob(const char* ns, const char* key, const void* data, size_t length) = 0;
    virtual esp_err_t erase_key(const char* ns, const char* key) = 0;
    virtual esp_err_t erase_namespace(const char* ns) = 0;
    virtual esp_err_t for_each(const char* ns, NvsEntryVisitor visitor, void* ctx) = 0;
};

} // namespace idf_hals
```

- `HalNvs` (target) inclui `nvs_flash.h`/`nvs.h`; compila só fora do Linux, como `hal_gpio.cpp`.
- `MockHalNvs` (host) usa um `std::map<std::string, std::vector<uint8_t>>` por namespace.
- Nenhum header de NVS entra no domínio ou no `HistoryAggregator`.

```cpp
class NvsHistoryStore final : public IHistoryStore {
public:
    explicit NvsHistoryStore(IHalNvs& nvs);
    esp_err_t load(HistoryAggregator& aggregator);
    esp_err_t save_bucket(HistoryRing ring, uint16_t slot, const HistoryBucket& bucket) override;
    esp_err_t save_all_time(const HistoryExtremes& extremes) override;
private:
    IHalNvs& nvs_;
};
```

## 7. Fluxo

```mermaid
flowchart LR
    SENSOR[Bmp280Sensor] --> APP[ThermometerApp]
    APP --> AGG[HistoryAggregator]
    AGG --> MIN[RollingExtremes 1440 min]
    AGG --> HOUR[RollingExtremes 720 h]
    AGG --> DAY[RollingExtremes 365 d]
    AGG --> STORE[NvsHistoryStore]
    STORE --> NVS[(NVS hist)]
    UI[UiController] --> AGG
```

## 8. Arquivos previstos

| Arquivo | Conteúdo | Linhas |
| :--- | :--- | ---: |
| `include/history_types.hpp` | `HistoryBucket`, `HistoryExtremes`, enums | ~60 |
| `include/rolling_extremes.hpp` | Template do ring (implementação inline) | ~180 |
| `include/history_aggregator.hpp` | Composição dos anéis e store | ~60 |
| `src/history_aggregator.cpp` | `add`, `extremes`, restore, rebuild | ~150 |
| `include/interfaces/i_history_store.hpp` | Contrato de persistência | ~40 |
| `include/mocks/mock_history_store.hpp` | Mock de host | ~40 |
| `include/nvs_history_store.hpp` | Adapter NVS | ~40 |
| `src/nvs_history_store.cpp` | Chaves, blobs, schema, boot | ~160 |
| `host_test/.../test_rolling_extremes.cpp` | Testes do ring | ~150 |
| `host_test/.../test_history_aggregator.cpp` | Testes dos períodos | ~150 |
| `host_test/.../test_nvs_history_store.cpp` | Testes com `MockHalNvs` | ~150 |

Todos abaixo de 300 linhas. O `HistoryAggregator` não inclui headers de hardware.

## 9. Testes

Host (Linux, `gtest`):

- Virada de bucket em 59,999 s / 60,000 s e em 3599,999 s / 3600,000 s.
- Wrap do ring (1440, 720, 365) e gap de vários buckets.
- Mín/máx exato contra uma implementação ingênua em sequências aleatórias.
- `LAST_7_D` = 168 horas, `LAST_30_D` = 720 horas, `LAST_365_D` = 365 dias.
- Conversão e clamp de temperatura/pressão; períodos sem dados retornam `valid == false`.
- `static_assert(sizeof(HistoryBucket) == 12)`.
- `MockHistoryStore`: `save_bucket` chamado uma vez por bucket finalizado.
- Reboot: restaurar buckets, chamar `resume_after_restore`, adicionar sample e verificar que o
  índice continua do último + 1.
- `NvsHistoryStore` + `MockHalNvs`: round-trip, schema divergente, chave corrompida/ausente,
  restauração e `rebuild_coarse_rings`.
- Não alocar `HistoryAggregator` na stack nos testes; usar fixture com `std::unique_ptr` ou
  membro estático.

On-target (futuro, `test_apps/integration_public`):

- Gravar alguns buckets, reiniciar a placa, verificar restauração.
- Teste de power-cycle real.

## 10. Ordem de implementação

1. `history_types.hpp` + `static_assert`.
2. `RollingExtremes` (RED → GREEN) com testes de rollover, gap e varredura.
3. `HistoryAggregator` com testes de períodos e conversão.
4. `IHistoryStore` + `MockHistoryStore`; testar o callback de finalização.
5. `IHalNvs` + `MockHalNvs` no `idf_hals`; testes de host.
6. `NvsHistoryStore` com `MockHalNvs`; round-trip e schema.
7. `HalNvs` no target, `partitions.csv` e inicialização da partição `hist`.
8. [parcial] Integrar no `ThermometerApp` e no `CompositionRoot` (amostragem + histórico + NVS); UI/botão pendentes.
9. [pendente] Teste on-target de persistência/power-cycle.

## 11. Riscos e limites

| Risco | Mitigação |
| :--- | :--- |
| `HistoryAggregator` de ~30 KiB na stack | Instanciar em `CompositionRoot` (estático/global) ou heap |
| Desgaste da NVS | Gravar só buckets finalizados; nunca o anel inteiro; partição de 256 KiB |
| Partição NVS padrão pequena | Partição dedicada `hist` de 256 KiB no `partitions.csv` |
| Queda de energia no meio do minuto | Perde no máximo o bucket corrente; `rebuild_coarse_rings` recupera hora/dia |
| Tempo desligado | Janelas são "últimos N buckets"; sem RTC/SNTP não há data |
| Índice após reboot | `resume_after_restore` fixa `time_base_us_` no maior índice persistido + 1 |
| Corrupção de entrada NVS | NVS tem CRC; ignorar entradas inválidas no boot |
| Pressão em deci-hPa | Resolução de 0,1 hPa; suficiente para o display |
| Estouro de `int16`/`uint16` | Clamp na borda; faixa física do BMP280 cabe |
| Três anéis recebem a mesma amostra | Custo desprezível a 5 s; mantém o código simples |
| Falha de escrita NVS | Contador e log; não bloquear o loop; perda possível no power-cycle |
| Escrita NVS bloqueia o loop | ~1 escrita/min; se necessário, mover para task/fila |
