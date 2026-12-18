#pragma once

#include <esp_err.h>
#include <utility>

namespace train::utils {
    template<typename Result>
    inline auto unwrap_or_abort(Result&& result) {
        ESP_ERROR_CHECK(result.has_value() ? ESP_OK : result.error());
        return std::move(*result);
    }
} // namespace train::utils
