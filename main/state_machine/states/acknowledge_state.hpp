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
            // start wifi and esp now
            m_ctx.wifi.init({ .mode = wifi_mode::esp_now });
            m_transport.start();

            // expecting to receive a acknowledge message
            m_transport.on_receive_message<discover, &acknowledge_state::on_acknowledged>(this);
        }

        void update() {
            mac_addr mac;
            
            if (xQueueReceive(m_queue, &mac, portMAX_DELAY)) {
                auto peer = m_transport.add_peer(mac);
                if (!peer.has_value()) {
                    return;
                }
                
                m_transport.send_message(*peer, acknowledge{});
            }
        }
        
        void on_exit() {
            m_transport.stop();
        }

    private:
        static void on_acknowledged(acknowledge, void* args, const esp_now_recv_info& info) {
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
