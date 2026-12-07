#pragma once

#include <atomic>
#include <cstdint>
#include <optional>
#include <cstring>

#include <esp_err.h>
#include <esp_log.h>
#include <esp_now.h>
#include <esp_mac.h>
#include <esp_random.h>
#include <freertos/FreeRTOS.h>

#include "common/peer.hpp"
#include "common/messages/messages.hpp"
#include "common/messages/message_registry.hpp"
#include "common/messages/types/registry_types.hpp"

namespace train {
    class transport {
    private:
        using registry = message_registry<messages>;

        struct message_request {
            mac_addr mac{};
            registry::payload payload{};
        };

    public:
        void start() {
            ESP_LOGI(c_tag, "starting");

            s_instance.store(this);

            m_queue = xQueueCreate(c_queue_length, sizeof(message_request));
            m_send_done = xSemaphoreCreateBinary();
            m_done = xSemaphoreCreateBinary();
            m_running = true;

            ESP_ERROR_CHECK(esp_now_init());
            ESP_ERROR_CHECK(esp_now_register_send_cb(transport::on_sent));
            ESP_ERROR_CHECK(esp_now_register_recv_cb(transport::on_receive));

            xTaskCreate(&transport::task_entry, c_tag, 4096, this, 3, &m_handle);
        }

        void stop() {
            ESP_LOGI(c_tag, "cleaning up");

            if (m_handle != nullptr) {
                m_running = false;
                // wait for task to finish
                xSemaphoreTake(m_done, portMAX_DELAY);
                m_handle = nullptr;
            }

            ESP_ERROR_CHECK(esp_now_deinit());

            s_instance.store(nullptr);

            if (m_queue)     { vQueueDelete(m_queue);         m_queue = nullptr; }
            if (m_send_done) { vSemaphoreDelete(m_send_done); m_send_done = nullptr; }
            if (m_done)      { vSemaphoreDelete(m_done);      m_done = nullptr; }
        }

        std::optional<peer> add_peer(const mac_addr& mac) {
            esp_now_peer_info_t info{};
            std::memcpy(info.peer_addr, mac.data(), mac.size());
            info.channel = 0;          // use default channel
            info.ifidx = WIFI_IF_STA;  // send/recv over wifi
            info.encrypt = false;      // dont need peer encryption

            const esp_err_t err = esp_now_add_peer(&info);
            if (err != ESP_OK && err != ESP_ERR_ESPNOW_EXIST) {
                ESP_LOGW(c_tag, "add peer failed: %s", esp_err_to_name(err));

                return std::nullopt;
            }

            return peer(mac);
        }

        void remove_peer(const peer& p) {
            const esp_err_t err = esp_now_del_peer(p.mac().data());
            if (err != ESP_OK) {
                ESP_LOGW(c_tag, "remove peer failed: %s", esp_err_to_name(err));
            }
        }

        template<message_type Message>
        bool send_message(const peer& p, const Message& message) {
            if (m_queue == nullptr) {
                ESP_LOGW(c_tag, "send_message called while stopped");

                return false;
            }

            constexpr auto payload = m_registry.create_message(message);
            if (!payload.has_value()) {
                ESP_LOGW(c_tag, "failed to create message");

                return false;
            }

            const message_request request {
                .mac = p.mac(),
                .payload = *payload
            };

            if (xQueueSend(m_queue, &request, 0) != pdTRUE) {
                ESP_LOGW(c_tag, "send queue full, message dropped");

                return false;
            }

            return true;
        }

        template<message_type Message, auto Fn>
        void on_receive_message(void* args) {
            m_registry.register_callback<Message, Fn>(args);
        }
        
    private:
        static void task_entry(void* arg) { static_cast<transport*>(arg)->run(); }

        void run() {
            message_request request;

            while (m_running) {
                // short timeout so we can notice m_running going false
                if (xQueueReceive(m_queue, &request, pdMS_TO_TICKS(c_poll_ms)) != pdTRUE) {
                    continue;
                }

                // clear a stale signal from a previous timed-out send
                xSemaphoreTake(m_send_done, 0);

                const auto& payload = request.payload;
                const esp_err_t err = esp_now_send(request.mac.data(), payload.data(), payload.size());
                if (err != ESP_OK) {
                    ESP_LOGE(c_tag, "send failed: %s", esp_err_to_name(err));

                    continue;
                }

                // wait until the driver reports this frame as sent (on_sent)
                if (xSemaphoreTake(m_send_done, pdMS_TO_TICKS(c_send_timeout_ms)) != pdTRUE) {
                    ESP_LOGW(c_tag, "timed out waiting for send callback");
                }

                // small random gap to reduce radio congestion
                vTaskDelay(pdMS_TO_TICKS(esp_random() % c_max_jitter_ms));
            }

            xSemaphoreGive(m_done);
            vTaskDelete(nullptr);
        }

        static void on_sent(const wifi_tx_info_t* info, esp_now_send_status_t status) {
            transport* self = s_instance.load();
            if (self == nullptr) return;

            ESP_LOGI(
                c_tag,
                "unicast to " MACSTR ": %s",
                MAC2STR(info->des_addr),
                status == ESP_NOW_SEND_SUCCESS ? "ACKed" : "no ACK"
            );

            xSemaphoreGive(self->m_send_done);
        }

        static void on_receive(const esp_now_recv_info* info, const uint8_t* data, int length) {
            transport* self = s_instance.load();
            if (self == nullptr) return;

            registry::payload_view payload { data, static_cast<size_t>(length) };
            std::optional<message_id> id = self->m_registry.get_message_id(payload);

            if (!id.has_value()) {
                ESP_LOGW(c_tag, "recieved a message with an invalid id!");
                return;
            }

            // dispatch message
            // issue with this is message callback must be short as this is within the wifi stack
            if (!self->m_registry.dispatch(*id, payload)) {
                ESP_LOGW(
                    c_tag, 
                    "failed to dispatch message, either recieved bad message or callback is not registered!"
                );
            }
        }

    private:
        static constexpr const char* c_tag = "transport";
        static constexpr UBaseType_t c_queue_length = 20;
        static constexpr uint32_t c_poll_ms = 100;
        static constexpr uint32_t c_send_timeout_ms = 100;
        static constexpr uint32_t c_max_jitter_ms = 50;

        registry m_registry;
        TaskHandle_t m_handle = nullptr;
        QueueHandle_t m_queue = nullptr;
        SemaphoreHandle_t m_send_done = nullptr;
        SemaphoreHandle_t m_done = nullptr;
        std::atomic<bool> m_running = false;

        inline static std::atomic<transport*> s_instance = nullptr;
    };
}
