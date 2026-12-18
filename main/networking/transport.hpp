#pragma once

#include <atomic>
#include <cstdint>
#include <cstring>
#include <optional>

#include <esp_err.h>
#include <esp_log.h>
#include <esp_now.h>
#include <esp_mac.h>
#include <esp_random.h>
#include <freertos/FreeRTOS.h>

#include "networking/peer.hpp"
#include "common/messages/messages.hpp"
#include "common/messages/message_registry.hpp"
#include "rtos/event_queue.hpp"
#include "rtos/semaphore.hpp"
#include "utils/unwrap.hpp"

namespace train {
    class transport {
    private:
        using registry = message_registry<const esp_now_recv_info&, messages>;

        struct message_request {
            mac_addr mac{};
            registry::payload payload{};
        };

    public:
        transport() = default;
        ~transport() { stop(); }

        transport(const transport&) = delete;
        transport& operator=(const transport&) = delete;
        
    public:
        void start() {
            if (m_running.load()) {
                ESP_LOGW(c_tag, "already started");
                return;
            }
            
            ESP_LOGI(c_tag, "starting");

            m_queue = utils::unwrap_or_abort(event_queue<message_request>::create(c_queue_length));
            m_send_done = utils::unwrap_or_abort(semaphore::create_binary());
            m_done = utils::unwrap_or_abort(semaphore::create_binary());
            
            s_instance.store(this);
            
            ESP_ERROR_CHECK(esp_now_init());
            ESP_ERROR_CHECK(esp_now_register_send_cb(transport::on_sent));
            ESP_ERROR_CHECK(esp_now_register_recv_cb(transport::on_receive));

            m_running.store(true);
            
            xTaskCreate(&transport::task_entry, c_tag, 4096, this, 3, &m_handle);
        }

        void stop() {
            if (m_running.exchange(false)) {
                return;
            }

            ESP_LOGI(c_tag, "cleaning up");

            m_done.take(portMAX_DELAY);
            m_handle = nullptr;

            ESP_ERROR_CHECK(esp_now_deinit());
            s_instance.store(nullptr);
        }

        template<message_type Message>
        bool send_message(const peer& p, const Message& message) {
            const auto payload = m_registry.create_message(message);
            if (!payload.has_value()) {
                ESP_LOGW(c_tag, "failed to create message");
                return false;
            }

            const message_request request{ .mac = p.mac(), .payload = *payload };
            
            if (!m_queue.send(request, 0)) {
                ESP_LOGW(c_tag, "send queue is null or full, message dropped");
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

            while (m_running.load()) {
                // short timeout so we can notice m_running going false
                if (!m_queue.receive(request, pdMS_TO_TICKS(c_poll_ms))) {
                    continue;
                }

                send(request);
                
                // small random gap to reduce radio congestion
                vTaskDelay(pdMS_TO_TICKS(esp_random() % c_max_jitter_ms));
            }

            m_done.give();
            vTaskDelete(nullptr);
        }

        void send(const message_request& request) {
            // clear a stale signal from a previous timed-out send
            m_send_done.take(0);

            // create peer to send message to
            if (!try_create_peer(request.mac)) return;

            const auto& payload = request.payload;
            const esp_err_t err = esp_now_send(request.mac.data(), payload.data(), payload.size());
            if (err != ESP_OK) {
                ESP_LOGE(c_tag, "send failed: %s", esp_err_to_name(err));
                return;
            }

            // wait for the send callback before the peer is removed
            if (!m_send_done.take(pdMS_TO_TICKS(c_send_timeout_ms))) {
                ESP_LOGW(c_tag, "timed out waiting for send callback");
            }

            remove_peer(request.mac);
        }
        
        bool try_create_peer(const mac_addr& mac) {
            esp_now_peer_info_t info{};
            std::memcpy(info.peer_addr, mac.data(), mac.size());
            info.channel = 0;          // use default channel
            info.ifidx = WIFI_IF_STA;  // send/recv over wifi
            info.encrypt = false;      // dont need peer encryption

            const esp_err_t err = esp_now_add_peer(&info);
            if (err != ESP_OK) {
                ESP_LOGW(c_tag, "add peer failed: %s", esp_err_to_name(err));

                return false;
            }

            return true;
        }

        void remove_peer(const mac_addr& mac) {
            const esp_err_t err = esp_now_del_peer(mac.data());
            if (err != ESP_OK) {
                ESP_LOGW(c_tag, "remove peer failed: %s", esp_err_to_name(err));
            }
        }
        
        static void on_sent(const wifi_tx_info_t* info, esp_now_send_status_t status) {
            transport* self = s_instance.load();
            if (self == nullptr) return;

            self->m_send_done.give();
        }

        static void on_receive(const esp_now_recv_info* info, const uint8_t* data, int length) {
            const transport* self = s_instance.load();
            
            if (self == nullptr || info == nullptr || data == nullptr || length <= 0) {
                return;
            }

            const registry::payload_view payload{ data, static_cast<size_t>(length) };
            const std::optional<message_id> id = self->m_registry.get_message_id(payload);
            if (!id.has_value()) {
                ESP_LOGW(c_tag, "received a message with an invalid id");
                return;
            }

            // can fail if
            // - dispatcher not registered
            // - bad messager
            self->m_registry.dispatch(*id, payload, *info);
        }

    private:
        static constexpr const char* c_tag = "transport";
        static constexpr UBaseType_t c_queue_length = 20;
        static constexpr uint32_t c_poll_ms = 100;
        static constexpr uint32_t c_send_timeout_ms = 100;
        static constexpr uint32_t c_max_jitter_ms = 50;

        registry m_registry;
        TaskHandle_t m_handle = nullptr;
        event_queue<message_request> m_queue;
        semaphore m_send_done;
        semaphore m_done;
        std::atomic<bool> m_running = false;

        inline static std::atomic<transport*> s_instance = nullptr;
    };
}
