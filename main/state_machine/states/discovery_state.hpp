#pragma once

#include <esp_log.h>
#include <esp_random.h>
#include <freertos/FreeRTOS.h>

#include "common/messages/message_registry.hpp"
#include "common/messages/messages.hpp"
#include "common/messages/messages/discover.hpp"
#include "common/peer.hpp"
#include "state_machine/states/wifi_start_state.hpp"

namespace train {
    class discovery_state {
    public:
        using super = wifi_start_state;

    public:
        void on_enter() {
            m_broadcast = peer::create(peer::broadcast_mac);
            
            if (!m_broadcast) {
                ESP_LOGE(c_tag, "failed to create broadcast peer");
                return;   // might transition to an error state
            }

            m_done = xSemaphoreCreateBinary();
            xTaskCreate(
                &discovery_state::task_entry,
                c_tag,
                4046,
                this,
                3,
                &m_handle
            );
        }

        void on_exit() {
            if (m_handle != nullptr) {
                xTaskNotifyGive(m_handle);                
                xSemaphoreTake(m_done, portMAX_DELAY);
                vSemaphoreDelete(m_done);
                
                m_handle = nullptr;
            }
        }

    private:
        static void task_entry(void* arg) { static_cast<discovery_state*>(arg)->run(); }

        void run() {
            while (true) {
                if (auto message = m_registry.create_message(discover{})) {
                    m_broadcast->send_message(*message);
                } 
                else {
                    ESP_LOGE(c_tag, "failed to build discover message");
                }
    
                // sleep until the next broadcast, or until on_exit() notifies it
                const uint32_t jitter_ms = esp_random() % 500;
                if (ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(2000 + jitter_ms)) > 0) break;
            }

            xSemaphoreGive(m_done);
            vTaskDelete(nullptr);
        }
        
    private:
        static constexpr const char* c_tag = "discovery";
        
        std::optional<peer> m_broadcast;
        message_registry<messages> m_registry;
        TaskHandle_t m_handle = nullptr;
        SemaphoreHandle_t m_done = nullptr;
    };
}