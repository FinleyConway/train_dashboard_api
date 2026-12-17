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
            // start wifi 
            m_ctx.wifi.init({ .mode = wifi_mode::esp_now });

            // create a broadcaster and start esp now
            m_transport.on_receive_message<acknowledge, &discovery_state::on_acknowledged>(this);
            m_transport.start();
        }

        void update() {
            if (m_acknowledged) {
                if (m_transport.send_message<acknowledge>(m_broadcast, {})) {
                    ESP_LOGI(c_tag, "found hub");
                    // transition state
                }
            }
            else {
                if (!m_transport.send_message<discover>(m_broadcast, {})) {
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
        static void on_acknowledged(acknowledge, void* args, const esp_now_recv_info& info) {
            auto& self = *static_cast<discovery_state*>(args);
            self.m_acknowledged = true;
        } 
        
    private:
        static constexpr const char* c_tag = "discovery";
        static constexpr uint32_t c_poll_ms = 500;
        
        //train_machine& m_machine;
        machine_contxt& m_ctx;

        transport m_transport;
        peer m_broadcast = peer::broadcaster();
        bool m_acknowledged = false;
    };
}
