// components/idf_hals/include/interfaces/i_hal_nvs.hpp
#pragma once

#include <cstddef>

#include "esp_err.h"

namespace idf_hals {

/**
 * @file i_hal_nvs.hpp
 * @brief Interface for ESP-IDF NVS key-value storage.
 */

using NvsEntryVisitor = void (*)(void* ctx, const char* key, const void* data, size_t length);

/**
 * @brief Host-safe aliases for the two NVS error conditions the domain cares about.
 *
 * The concrete target HAL maps ESP_ERR_NVS_NOT_FOUND and
 * ESP_ERR_NVS_INVALID_LENGTH to these generic esp_err_t values so domain code
 * and mocks never include nvs.h.
 */
constexpr esp_err_t kNvsNotFound = ESP_ERR_NOT_FOUND;
constexpr esp_err_t kNvsInvalidLength = ESP_ERR_INVALID_SIZE;

/**
 * @interface IHalNvs
 * @brief Interface for the ESP-IDF NVS store.
 */
class IHalNvs
{
public:
    virtual ~IHalNvs() = default;

    /** @copydoc nvs_flash_init_partition() */
    virtual esp_err_t init_partition(const char* partition) = 0;

    /** @copydoc nvs_get_blob() */
    virtual esp_err_t read_blob(const char* ns, const char* key, void* out, size_t& length) = 0;

    /** @copydoc nvs_set_blob() */
    virtual esp_err_t write_blob(const char* ns, const char* key, const void* data, size_t length) = 0;

    /** @copydoc nvs_erase_key() */
    virtual esp_err_t erase_key(const char* ns, const char* key) = 0;

    /** @copydoc nvs_erase_all() */
    virtual esp_err_t erase_namespace(const char* ns) = 0;

    /** @brief Visits every blob entry in a namespace via nvs_entry_find()/nvs_entry_next(). */
    virtual esp_err_t for_each(const char* ns, NvsEntryVisitor visitor, void* ctx) = 0;
};

} // namespace idf_hals
