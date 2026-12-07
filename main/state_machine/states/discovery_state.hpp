#pragma once

#include <esp_log.h>
#include <esp_now.h>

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

            
            // maybe have transport allow to have continuous messages
            // handled inside class?
        }

        void on_exit() {
            m_transport.stop();
        }

    private:
        static constexpr const char* c_tag = "discovery";
        
        //train_machine& m_machine;
        machine_contxt& m_ctx;

        transport m_transport;
        std::optional<peer> m_broadcast;
    };
}
