#pragma once

#include <esp_log.h>

#include "common/transport.hpp"
#include "state_machine/machine_context.hpp"
#include "common/messages/messages/discover.hpp"

namespace train {
    class discovery_state {
    public:
        discovery_state(machine_contxt& ctx) :
            //m_machine(machine),
            m_ctx(ctx)
        {
        }

    public:
        void on_enter() {
            // start wifi and esp now
            m_ctx.wifi.init({ .mode = wifi_mode::esp_now });
            m_transport.start();

            // create a broadcast peer to find hub
            m_broadcast = m_transport.add_peer(peer::broadcast_mac);
            if (!m_broadcast.has_value()) {
                ESP_LOGE(c_tag, "failed to register broadcast peer");

                // maybe transition to a error state?
            }

            // expecting to receive a acknowledge message
            m_transport.on_receive_message<acknowledge, &discovery_state::on_acknowledged>(this);
        }

        void update() {
            if (m_acknowledged) {
                if (m_transport.send_message<acknowledge>(*m_broadcast, {})) {
                    ESP_LOGI(c_tag, "found hub");
                    // transition state
                }
            }
            else {
                if (!m_transport.send_message<discover>(*m_broadcast, {})) {
                    ESP_LOGW(c_tag, "failing to send discover message");
                }
                else {
                    ESP_LOGI(c_tag, "discover broadcast sent");
                }
            }

            vTaskDelay(pdMS_TO_TICKS(c_poll_ms));
        }
        
        void on_exit() {
            m_transport.stop();
        }

    private:
        static void on_acknowledged(acknowledge, void* args) {
            auto& self = *static_cast<discovery_state*>(args);
            self.m_acknowledged = true;
        } 
        
    private:
        static constexpr const char* c_tag = "discovery";
        static constexpr uint32_t c_poll_ms = 500;
        
        //train_machine& m_machine;
        machine_contxt& m_ctx;

        transport m_transport;
        std::optional<peer> m_broadcast;
        bool m_acknowledged = false;
    };
}
