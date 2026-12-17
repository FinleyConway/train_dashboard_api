#pragma once

#include <cstddef>
#include <expected>

#include <esp_err.h>
#include <esp_log.h>
#include <freertos/FreeRTOS.h>

#include "rtos/wrap.hpp"    

namespace train {
    template<typename QueueItem>
    class event_queue {
        static_assert(std::is_trivially_copyable_v<QueueItem>);
        
    public:
        static std::expected<event_queue, esp_err_t> create(size_t size) {
            auto handle = helper::wrap(xQueueCreate(size, sizeof(QueueItem)));
            if (handle == nullptr) {
                return std::unexpected(ESP_ERR_NO_MEM);
            }

            return event_queue{ std::move(handle) };
        }

        event_queue() = default;
        
        event_queue(const event_queue&) = delete;
        event_queue& operator=(const event_queue&) = delete;

        event_queue(event_queue&&) noexcept = default;
        event_queue& operator=(event_queue&&) noexcept = default;

    public:
        bool send(const QueueItem& item, TickType_t block_ticks = 0) {
            if (!valid()) {
                ESP_LOGE(c_tag, "event queue has not been created");

                return false;
            }
            
            return xQueueSend(m_handle.get(), &item, block_ticks) == pdPASS;
        }

        bool receive(QueueItem& out, TickType_t timeout_ticks = portMAX_DELAY) {
            if (!valid()) {
                ESP_LOGE(c_tag, "event queue has not been created");

                return false;
            }
            
            return xQueueReceive(m_handle.get(), &out, timeout_ticks) == pdPASS;
        }

        bool valid() const { 
            return m_handle != nullptr; 
        }
        
    private:
        explicit event_queue(helper::rtos_handle handle) : m_handle(std::move(handle)) {
        }
        
    private:
        static constexpr const char* c_tag = "event_queue";
            
        helper::rtos_handle m_handle = nullptr;
    };
}