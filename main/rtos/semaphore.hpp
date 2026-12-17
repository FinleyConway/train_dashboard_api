#pragma once

#include <expected>

#include <esp_err.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>

#include "rtos/wrap.hpp"

namespace train {
    class semaphore {
    public:
        static std::expected<semaphore, esp_err_t> create_binary() {
            auto handle = helper::wrap(xSemaphoreCreateBinary());
            if (handle == nullptr) {
                return std::unexpected(ESP_ERR_NO_MEM);
            }

            return semaphore{ std::move(handle) };
        }
        
        semaphore() = default;
        
        semaphore(const semaphore&) = delete;
        semaphore& operator=(const semaphore&) = delete;
        
        semaphore(semaphore&&) noexcept = default;
        semaphore& operator=(semaphore&&) noexcept = default;

    public:
        bool give() {
            if (!valid()) {
                ESP_LOGE(c_tag, "semaphore has not been created");
                
                return false;
            }
            
            return xSemaphoreGive(m_handle.get()) == pdTRUE;
        }

        bool take(TickType_t timeout_ticks = portMAX_DELAY) {
            if (!valid()) {
                ESP_LOGE(c_tag, "semaphore has not been created");
                
                return false;
            }
            
            return xSemaphoreTake(m_handle.get(), timeout_ticks) == pdTRUE;
        }
        
        bool valid() const { 
            return m_handle != nullptr; 
        }

    private:
        explicit semaphore(helper::rtos_handle h) : m_handle(std::move(h)) {}

    private:
        static constexpr const char* c_tag = "semaphore";
        
        helper::rtos_handle m_handle;
    };
}