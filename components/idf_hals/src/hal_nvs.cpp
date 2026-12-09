// components/idf_hals/src/hal_nvs.cpp
#include "nvs.h"
#include "nvs_flash.h"

#include "hal_nvs.hpp"

namespace idf_hals {

namespace {

constexpr size_t kMaxBlobSize = 128;

esp_err_t open_namespace(const std::string& partition, const char* ns, nvs_open_mode_t mode, nvs_handle_t& handle)
{
    const char* partition_name = partition.empty() ? nullptr : partition.c_str();
    return nvs_open_from_partition(partition_name, ns, mode, &handle);
}

esp_err_t normalize_read_error(esp_err_t err)
{
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return kNvsNotFound;
    }
    if (err == ESP_ERR_NVS_INVALID_LENGTH) {
        return kNvsInvalidLength;
    }
    return err;
}

} // namespace

esp_err_t HalNvs::init_partition(const char* partition)
{
    if (partition == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    partition_ = partition;
    return nvs_flash_init_partition(partition);
}

esp_err_t HalNvs::read_blob(const char* ns, const char* key, void* out, size_t& length)
{
    nvs_handle_t handle = 0;
    esp_err_t err = open_namespace(partition_, ns, NVS_READONLY, handle);
    if (err != ESP_OK) {
        return normalize_read_error(err);
    }

    err = nvs_get_blob(handle, key, out, &length);
    nvs_close(handle);
    return normalize_read_error(err);
}

esp_err_t HalNvs::write_blob(const char* ns, const char* key, const void* data, size_t length)
{
    nvs_handle_t handle = 0;
    esp_err_t err = open_namespace(partition_, ns, NVS_READWRITE, handle);
    if (err != ESP_OK) {
        return err;
    }

    err = nvs_set_blob(handle, key, data, length);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);
    return err;
}

esp_err_t HalNvs::erase_key(const char* ns, const char* key)
{
    nvs_handle_t handle = 0;
    esp_err_t err = open_namespace(partition_, ns, NVS_READWRITE, handle);
    if (err != ESP_OK) {
        return normalize_read_error(err);
    }

    err = nvs_erase_key(handle, key);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);
    return normalize_read_error(err);
}

esp_err_t HalNvs::erase_namespace(const char* ns)
{
    nvs_handle_t handle = 0;
    esp_err_t err = open_namespace(partition_, ns, NVS_READWRITE, handle);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK;
    }
    if (err != ESP_OK) {
        return err;
    }

    err = nvs_erase_all(handle);
    if (err == ESP_OK) {
        err = nvs_commit(handle);
    }
    nvs_close(handle);
    return err;
}

esp_err_t HalNvs::for_each(const char* ns, NvsEntryVisitor visitor, void* ctx)
{
    if (visitor == nullptr) {
        return ESP_ERR_INVALID_ARG;
    }

    nvs_handle_t handle = 0;
    esp_err_t err = open_namespace(partition_, ns, NVS_READONLY, handle);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        return ESP_OK;
    }
    if (err != ESP_OK) {
        return err;
    }

    nvs_iterator_t it = nullptr;
    err = nvs_entry_find_in_handle(handle, NVS_TYPE_BLOB, &it);
    while (err == ESP_OK && it != nullptr) {
        nvs_entry_info_t info = {};
        err = nvs_entry_info(it, &info);
        if (err != ESP_OK) {
            break;
        }

        uint8_t buffer[kMaxBlobSize] = {};
        size_t length = sizeof(buffer);
        const esp_err_t read_err = nvs_get_blob(handle, info.key, buffer, &length);
        if (read_err == ESP_OK) {
            visitor(ctx, info.key, buffer, length);
        }

        err = nvs_entry_next(&it);
    }

    nvs_release_iterator(it);
    nvs_close(handle);
    return err == ESP_ERR_NVS_NOT_FOUND ? ESP_OK : err;
}

} // namespace idf_hals
