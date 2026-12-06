#pragma once

#include <esp_log.h>
#include <esp_now.h>

#include "state_machine/machine_context.hpp"

namespace train {
    class wifi_start_state {
    public:
        wifi_start_state(machine_contxt& ctx) :
            //m_machine(machine),
            m_ctx(ctx)
        {
        }

    public:
        void on_enter() {
            m_ctx.wifi.init({
                .mode = wifi_mode::esp_now
            });

            ESP_ERROR_CHECK(esp_now_init());
            //ESP_ERROR_CHECK(esp_now_register_send_cb(on_sent_train));
            //ESP_ERROR_CHECK(esp_now_register_recv_cb(on_recv_train));
        }

        void on_exit() {
            // unregister discover/ack reading
            ESP_ERROR_CHECK(esp_now_unregister_recv_cb());
            ESP_ERROR_CHECK(esp_now_unregister_send_cb());
        }

    private:
        //train_machine& m_machine;
        machine_contxt& m_ctx;
    };
}
