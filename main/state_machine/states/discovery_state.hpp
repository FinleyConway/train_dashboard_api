#pragma once

#include <esp_log.h>
#include <esp_now.h>

#include "common/messages/messages/discover.hpp"
#include "common/transport.hpp"
#include "state_machine/machine_context.hpp"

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
            m_ctx.wifi.init({
                .mode = wifi_mode::esp_now
            });

            m_transport.start();

            // create a broadcast peer to find hub
            m_broadcast = m_transport.add_peer(peer::broadcast_mac);
            if (!m_broadcast.has_value()) {
                ESP_LOGE(c_tag, "failed to register broadcast peer");

                // maybe transition to a error state?
            }

            // expecting to receive a acknowledge message
            m_transport.on_receive_message<acknowledge, &discovery_state::on_acknowledged>(this);
            
            // maybe have transport allow to have continuous messages
            // handled inside class?
        }

        void update() {
            ESP_LOGI(c_tag, "updating!");
        }
        
        void on_exit() {
            m_transport.stop();
        }

    private:
        static void on_acknowledged(acknowledge, void* args) {
            auto& self = *static_cast<discovery_state*>(args);

            // send acknowledge to hub for confirmation
            if (self.m_transport.send_message(*self.m_broadcast, acknowledge{})) {
                return;
            }

            // transition state
            // this might cause issues since i would clean up esp now inside its own callback???
            // maybe provide an task for states that can be used?
            // maybe put to sleep if not used etc
        } 
        
    private:
        static constexpr const char* c_tag = "discovery";
        
        //train_machine& m_machine;
        machine_contxt& m_ctx;

        transport m_transport;
        std::optional<peer> m_broadcast;
    };
}
