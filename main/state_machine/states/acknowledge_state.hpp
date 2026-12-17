#pragma once

#include <esp_log.h>

#include "common/peer.hpp"
#include "common/transport.hpp"
#include "rtos/event_queue.hpp"
#include "state_machine/machine_context.hpp"
#include "common/messages/messages/discover.hpp"
#include "utils/unwrap.hpp"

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
            m_queue = utils::unwrap_or_abort(event_queue<mac_addr>::create(20));
            
            // start wifi and esp now
            m_ctx.wifi.init({ .mode = wifi_mode::esp_now });

            // expecting to receive a acknowledge message
            m_transport.on_receive_message<discover, &acknowledge_state::on_discover>(this);
            m_transport.on_receive_message<acknowledge, &acknowledge_state::on_acknowldege>(this);
            m_transport.start();
        }

        void update() {
            ESP_LOGI(c_tag, "waiting for new trains...");

            mac_addr mac;
            m_queue.receive(mac, portMAX_DELAY);

            const auto found_peer = peer(mac);
            
            ESP_LOGI(c_tag, "sending ackowledge");
            
            m_transport.send_message(found_peer, acknowledge{});
        }
        
        void on_exit() {
            m_transport.stop();
        }

    private:
        static void on_discover(discover, void* args, const esp_now_recv_info& info) {
            auto& self = *static_cast<acknowledge_state*>(args);

            mac_addr src_address;
            std::copy_n(info.src_addr, src_address.size(), src_address.begin());
            
            self.m_queue.send(src_address, 0);
        } 

        static void on_acknowldege(acknowledge, void* args, const esp_now_recv_info& info) {
            ESP_LOGI(c_tag, "sending confirmation ack");
        } 
        
    private:
        static constexpr const char* c_tag = "acknowledge";
        
        //train_machine& m_machine;
        machine_contxt& m_ctx;

        transport m_transport;
        peer m_broadcast;
        event_queue<mac_addr> m_queue;
    };
}
