# idf_hals

Local subset of the `idf_hals` component from the `smart-farm-hub` repository.

- Origin: `smart-farm-hub/components/idf_hals`
- Copied on: 2026-12-08
- Scope: `timer`, `sys_rom`, `freertos`, `i2c`, `gpio`, and `nvs` (added incrementally)
- Adaptations: see `docs/architecture.md`, section 5.2.

The local component is named `idf_hals` to avoid a name clash with the ESP-IDF
built-in `hal` component.
