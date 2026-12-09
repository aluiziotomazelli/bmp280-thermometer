// components/idf_hals/include/hal_nvs.hpp
#pragma once

#include <string>

#include "interfaces/i_hal_nvs.hpp"

namespace idf_hals {

/**
 * @file hal_nvs.hpp
 * @brief Thin wrapper for ESP-IDF NVS functions.
 */
class HalNvs : public IHalNvs
{
public:
    HalNvs() = default;
    ~HalNvs() override = default;

    /** @copydoc IHalNvs::init_partition */
    esp_err_t init_partition(const char* partition) override;

    /** @copydoc IHalNvs::read_blob */
    esp_err_t read_blob(const char* ns, const char* key, void* out, size_t& length) override;

    /** @copydoc IHalNvs::write_blob */
    esp_err_t write_blob(const char* ns, const char* key, const void* data, size_t length) override;

    /** @copydoc IHalNvs::erase_key */
    esp_err_t erase_key(const char* ns, const char* key) override;

    /** @copydoc IHalNvs::erase_namespace */
    esp_err_t erase_namespace(const char* ns) override;

    /** @copydoc IHalNvs::for_each */
    esp_err_t for_each(const char* ns, NvsEntryVisitor visitor, void* ctx) override;

private:
    std::string partition_;
};

} // namespace idf_hals
