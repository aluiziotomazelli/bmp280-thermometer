// components/idf_hals/include/mocks/mock_hal_nvs.hpp
#pragma once

#include <cstddef>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "gmock/gmock.h"

#include "interfaces/i_hal_nvs.hpp"

namespace idf_hals {

/**
 * @brief Stateful NVS mock backed by in-memory namespace maps.
 *
 * The default actions implement round-trip storage so NvsHistoryStore can be
 * tested without a real NVS partition. Tests can still override any method
 * with EXPECT_CALL when an error path is needed.
 */
class MockHalNvs : public IHalNvs
{
public:
    MockHalNvs()
    {
        using ::testing::_;
        ON_CALL(*this, init_partition(_)).WillByDefault([this](const char* partition) {
            return init_partition_impl(partition);
        });
        ON_CALL(*this, read_blob(_, _, _, _))
            .WillByDefault([this](const char* ns, const char* key, void* out, size_t& length) {
                return read_blob_impl(ns, key, out, length);
            });
        ON_CALL(*this, write_blob(_, _, _, _))
            .WillByDefault([this](const char* ns, const char* key, const void* data, size_t length) {
                return write_blob_impl(ns, key, data, length);
            });
        ON_CALL(*this, erase_key(_, _)).WillByDefault([this](const char* ns, const char* key) {
            return erase_key_impl(ns, key);
        });
        ON_CALL(*this, erase_namespace(_)).WillByDefault([this](const char* ns) { return erase_namespace_impl(ns); });
        ON_CALL(*this, for_each(_, _, _)).WillByDefault([this](const char* ns, NvsEntryVisitor visitor, void* ctx) {
            return for_each_impl(ns, visitor, ctx);
        });
    }

    MOCK_METHOD(esp_err_t, init_partition, (const char* partition), (override));
    MOCK_METHOD(esp_err_t, read_blob, (const char* ns, const char* key, void* out, size_t& length), (override));
    MOCK_METHOD(esp_err_t, write_blob, (const char* ns, const char* key, const void* data, size_t length), (override));
    MOCK_METHOD(esp_err_t, erase_key, (const char* ns, const char* key), (override));
    MOCK_METHOD(esp_err_t, erase_namespace, (const char* ns), (override));
    MOCK_METHOD(esp_err_t, for_each, (const char* ns, NvsEntryVisitor visitor, void* ctx), (override));

    void seed_blob(const char* ns, const char* key, const void* data, size_t length)
    {
        (void)write_blob_impl(ns, key, data, length);
    }

    bool has_blob(const char* ns, const char* key) const
    {
        const auto ns_it = data_.find(ns == nullptr ? std::string{} : std::string{ns});
        if (ns_it == data_.end()) {
            return false;
        }
        return ns_it->second.find(key == nullptr ? std::string{} : std::string{key}) != ns_it->second.end();
    }

    size_t blob_count(const char* ns) const
    {
        const auto ns_it = data_.find(ns == nullptr ? std::string{} : std::string{ns});
        return ns_it == data_.end() ? 0 : ns_it->second.size();
    }

private:
    esp_err_t init_partition_impl(const char* partition)
    {
        if (partition == nullptr) {
            return ESP_ERR_INVALID_ARG;
        }
        partition_ = partition;
        return ESP_OK;
    }

    esp_err_t read_blob_impl(const char* ns, const char* key, void* out, size_t& length) const
    {
        if (ns == nullptr || key == nullptr) {
            return ESP_ERR_INVALID_ARG;
        }

        const auto ns_it = data_.find(ns);
        if (ns_it == data_.end()) {
            return kNvsNotFound;
        }
        const auto key_it = ns_it->second.find(key);
        if (key_it == ns_it->second.end()) {
            return kNvsNotFound;
        }

        const std::vector<uint8_t>& value = key_it->second;
        if (out == nullptr) {
            length = value.size();
            return ESP_OK;
        }
        if (length < value.size()) {
            length = value.size();
            return kNvsInvalidLength;
        }

        if (!value.empty()) {
            std::memcpy(out, value.data(), value.size());
        }
        length = value.size();
        return ESP_OK;
    }

    esp_err_t write_blob_impl(const char* ns, const char* key, const void* data, size_t length)
    {
        if (ns == nullptr || key == nullptr || (data == nullptr && length != 0)) {
            return ESP_ERR_INVALID_ARG;
        }

        std::vector<uint8_t>& value = data_[ns][key];
        if (length == 0) {
            value.clear();
            return ESP_OK;
        }

        const auto* bytes = static_cast<const uint8_t*>(data);
        value.assign(bytes, bytes + length);
        return ESP_OK;
    }

    esp_err_t erase_key_impl(const char* ns, const char* key)
    {
        if (ns == nullptr || key == nullptr) {
            return ESP_ERR_INVALID_ARG;
        }

        const auto ns_it = data_.find(ns);
        if (ns_it == data_.end()) {
            return kNvsNotFound;
        }
        return ns_it->second.erase(key) == 0 ? kNvsNotFound : ESP_OK;
    }

    esp_err_t erase_namespace_impl(const char* ns)
    {
        if (ns == nullptr) {
            return ESP_ERR_INVALID_ARG;
        }
        data_.erase(ns);
        return ESP_OK;
    }

    esp_err_t for_each_impl(const char* ns, NvsEntryVisitor visitor, void* ctx) const
    {
        if (ns == nullptr || visitor == nullptr) {
            return ESP_ERR_INVALID_ARG;
        }

        const auto ns_it = data_.find(ns);
        if (ns_it == data_.end()) {
            return ESP_OK;
        }

        for (const auto& entry : ns_it->second) {
            const void* data = entry.second.empty() ? nullptr : entry.second.data();
            visitor(ctx, entry.first.c_str(), data, entry.second.size());
        }
        return ESP_OK;
    }

    std::string partition_;
    std::map<std::string, std::map<std::string, std::vector<uint8_t>>> data_;
};

} // namespace idf_hals
