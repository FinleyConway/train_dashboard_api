#pragma once

#include <esp_log.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <nvs_flash.h>

namespace train {
    class wifi_start_state {
    public:
        void on_enter() {
            wifi_init();
    
            ESP_ERROR_CHECK(esp_now_init());
            //ESP_ERROR_CHECK(esp_now_register_send_cb(on_sent_train));
            //ESP_ERROR_CHECK(esp_now_register_recv_cb(on_recv_train));
        }

        void on_exit() {}

    private:
        static constexpr uint8_t wifi_channel = 1;
        
        void wifi_init() {
            esp_err_t ret = nvs_flash_init();
            
            if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
                ESP_ERROR_CHECK(nvs_flash_erase());
                ESP_ERROR_CHECK(nvs_flash_init());
            }
            
            ESP_ERROR_CHECK(esp_netif_init());
            ESP_ERROR_CHECK(esp_event_loop_create_default());
            
            wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
            ESP_ERROR_CHECK(esp_wifi_init(&cfg));
            ESP_ERROR_CHECK(esp_wifi_set_storage(WIFI_STORAGE_RAM));
            ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
            ESP_ERROR_CHECK(esp_wifi_start());
            ESP_ERROR_CHECK(esp_wifi_set_channel(wifi_channel, WIFI_SECOND_CHAN_NONE));
        }
    };
}
