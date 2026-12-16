#pragma once

#include <esp_log.h>
#include <freertos/FreeRTOS.h>

#include "common/peer.hpp"
#include "common/transport.hpp"
#include "state_machine/machine_context.hpp"
#include "common/messages/messages/discover.hpp"

namespace train {
    class acknowledge_state {
    public:
        acknowledge_state(machine_contxt& ctx) :
            //m_machine(machine),
            m_ctx(ctx)
        {
        }

    public:
        void on_enter() {
            m_queue = xQueueCreate(20, sizeof(mac_addr));
            
            // start wifi and esp now
            m_ctx.wifi.init({ .mode = wifi_mode::esp_now });

            // expecting to receive a acknowledge message
            m_transport.on_receive_message<discover, &acknowledge_state::on_acknowledged>(this);
            m_transport.start();
        }

        void update() {
            ESP_LOGI(c_tag, "waiting for new trains...");

            mac_addr mac;
            xQueueReceive(m_queue, &mac, portMAX_DELAY);

            ESP_LOGI(c_tag, "found a new train");
            auto peer = m_transport.add_peer(mac);
            if (!peer.has_value()) {
                ESP_LOGW(c_tag, "failed to create peer");
                return;
            }

            ESP_LOGI(c_tag, "sending ackowledge");
            
            m_transport.send_message(*peer, acknowledge{});
        }
        
        void on_exit() {
            m_transport.stop();

            vQueueDelete(m_queue);
            m_queue = nullptr;
        }

    private:
        static void on_acknowledged(discover, void* args, const esp_now_recv_info& info) {
            auto& self = *static_cast<acknowledge_state*>(args);

            mac_addr src_address;
            std::copy_n(info.src_addr, src_address.size(), src_address.begin());
            
            xQueueSend(self.m_queue, &src_address, 0);
        } 
        
    private:
        static constexpr const char* c_tag = "acknowledge";
        
        //train_machine& m_machine;
        machine_contxt& m_ctx;

        transport m_transport;
        peer m_broadcast;
        QueueHandle_t m_queue = nullptr;
    };
}
