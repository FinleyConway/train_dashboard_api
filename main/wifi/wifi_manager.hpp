#pragma once

#include <cstdint>
#include <cstring>
#include <string_view>

#include <esp_err.h>
#include <esp_log.h>
#include <esp_wifi.h>
#include <esp_event.h>
#include <esp_netif.h>
#include <nvs_flash.h>
#include <freertos/FreeRTOS.h>

namespace train {
    enum class wifi_mode : uint8_t {
        esp_now,        // to setup drivers for esp_now
        esp_now_wifi    // like esp_now but to allow to connect to a AP
    };

    struct wifi_manager_spec {
        wifi_mode mode = wifi_mode::esp_now;
        uint8_t channel = 1;
        uint8_t max_retries = 5;
    };

    using wifi_lost_connect_cb = void(*)(void* args);
    
    class wifi_manager {
    public:
        wifi_manager() = default;
        
        ~wifi_manager() {
            if (m_events != nullptr) {
                esp_event_handler_unregister(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &on_event);
                esp_event_handler_unregister(IP_EVENT,   IP_EVENT_STA_GOT_IP,         &on_event);
                vEventGroupDelete(m_events);
            }
        }
        
        wifi_manager(const wifi_manager&) = delete;
        wifi_manager& operator=(const wifi_manager&) = delete;
        
        wifi_manager(wifi_manager&&) = delete;
        wifi_manager& operator=(wifi_manager&&) = delete;
                
    public:
        esp_err_t init(const wifi_manager_spec& spec) {
            if (m_initialised) return ESP_OK;

            // start nvs flash 
            esp_err_t ret = nvs_flash_init();
            if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
                ESP_ERROR_CHECK(nvs_flash_erase());
                ret = nvs_flash_init();
            }
            ESP_ERROR_CHECK(ret);

            // start the tcp/ip stack
            ESP_ERROR_CHECK(esp_netif_init());
            ESP_ERROR_CHECK(esp_event_loop_create_default());

            if (spec.mode == wifi_mode::esp_now_wifi) {
                 // if the device can connect to an access point, create callbacks
                m_events = xEventGroupCreate();
                ESP_ERROR_CHECK(esp_event_handler_register(WIFI_EVENT, WIFI_EVENT_STA_DISCONNECTED, &on_event, this));
                ESP_ERROR_CHECK(esp_event_handler_register(IP_EVENT,   IP_EVENT_STA_GOT_IP,         &on_event, this));
                
                 esp_netif_create_default_wifi_sta();
             }

             // configure wifi config
            const wifi_storage_t storage_type = spec.mode == wifi_mode::esp_now_wifi
                ? WIFI_STORAGE_FLASH
                : WIFI_STORAGE_RAM;
            
            // start wifi
            wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
            ESP_ERROR_CHECK(esp_wifi_init(&cfg));
            ESP_ERROR_CHECK(esp_wifi_set_storage(storage_type)); 
            ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
            ESP_ERROR_CHECK(esp_wifi_start());
            ESP_ERROR_CHECK(esp_wifi_set_ps(WIFI_PS_NONE));
            ESP_ERROR_CHECK(esp_wifi_set_channel(spec.channel, WIFI_SECOND_CHAN_NONE));
            
            m_mode = spec.mode;
            m_channel = spec.channel;
            m_max_retries = spec.max_retries;
            m_initialised = true;
            
            return ESP_OK;
        }

        esp_err_t try_connect(std::string_view ssid, std::string_view password) {
            if (!ready()) return ESP_ERR_INVALID_STATE;

            ESP_LOGI(c_tag, "trying to connect with paramaters");

            wifi_config_t cfg{};
            const bool invalid_ssid = ssid.empty() || ssid.size() > sizeof(cfg.sta.ssid);
            const bool invalid_password = password.empty() || password.size() > sizeof(cfg.sta.password);

            if (invalid_ssid || invalid_password) return ESP_ERR_INVALID_ARG;

            // copy ssid and password to config
            std::memcpy(cfg.sta.ssid,     ssid.data(),     ssid.size());
            std::memcpy(cfg.sta.password, password.data(), password.size());
            cfg.sta.threshold.authmode = password.empty() ? WIFI_AUTH_OPEN : WIFI_AUTH_WPA2_PSK;

            esp_wifi_disconnect();     
            
            esp_err_t err = esp_wifi_set_config(WIFI_IF_STA, &cfg);
            if (err != ESP_OK) {
                return err;
            }

            begin_attempt();
            
            return esp_wifi_connect();
        }
        
        esp_err_t connect_from_nvs() {
            if (!ready()) return ESP_ERR_INVALID_STATE;

            ESP_LOGI(c_tag, "connecting with nvs");
            
            wifi_config_t cfg{};

            esp_err_t err = esp_wifi_get_config(WIFI_IF_STA, &cfg);
            if (err != ESP_OK) return err;
            if (cfg.sta.ssid[0] == '\0') return ESP_ERR_NOT_FOUND; // nothing stored
                
            begin_attempt();
            
            return esp_wifi_connect();
        }

        bool wait_connection(TickType_t timeout = pdMS_TO_TICKS(10000)) {
            if (!ready()) return false;
            
            ESP_LOGI(c_tag, "trying to connect");

            const EventBits_t bits = xEventGroupWaitBits(
                m_events,
                c_bit_connected | c_bit_failed,
                pdFALSE,
                pdFALSE,
                timeout
            );

            return (bits & c_bit_connected);
        }
        
        bool connected() const {
            if (!ready()) return false;
            
            return m_events && (xEventGroupGetBits(m_events) & c_bit_connected);
        }

        void set_lost_connect_cb(wifi_lost_connect_cb cb, void* args = nullptr) {
            m_callback = cb;
            m_callback_args = args;
        }
        
    private:
        bool ready() const { 
            return m_initialised && m_mode == wifi_mode::esp_now_wifi; 
        }

        void begin_attempt() {
            xEventGroupClearBits(m_events, c_bit_connected | c_bit_failed);
            xEventGroupClearBits(m_events, c_bit_want);
            m_retries = 0;
        }
        
        static void on_event(void* args, esp_event_base_t base, int32_t id, void*) {
            auto& self = *static_cast<wifi_manager*>(args);

            if (base == WIFI_EVENT && id == WIFI_EVENT_STA_DISCONNECTED) {
                xEventGroupClearBits(self.m_events, c_bit_connected);
                
                // not wanting connection
                const bool want = xEventGroupGetBits(self.m_events) & c_bit_want;

                if (self.m_was_connected) {
                    self.m_was_connected = false;

                    if (self.m_callback != nullptr && want)
                    self.m_callback(self.m_callback_args);
                } 
                
                if (!want) return;             

                if (self.m_retries++ < self.m_max_retries) {
                    ESP_LOGI(c_tag, "failed to connect, retrying...");
                    
                    esp_wifi_connect();
                }
                else {
                    ESP_LOGI(c_tag, "failed to connect");

                    xEventGroupClearBits(self.m_events, c_bit_want);
                    xEventGroupSetBits(self.m_events, c_bit_failed);
                }
            }
            else if (base == IP_EVENT && id == IP_EVENT_STA_GOT_IP) {
                ESP_LOGI(c_tag, "connected");
                
                self.m_retries = 0;
                self.m_was_connected = true;
                xEventGroupSetBits(self.m_events, c_bit_connected);
            }
        }
        
    private:
        static constexpr const char* c_tag = "wifi_manager";
        static constexpr EventBits_t c_bit_connected = BIT0;
        static constexpr EventBits_t c_bit_failed    = BIT1;
        static constexpr EventBits_t c_bit_want      = BIT2;
        
        bool m_initialised = false;
        bool m_was_connected = false; 
        wifi_mode m_mode = wifi_mode::esp_now;
        uint8_t m_channel = 1;
        uint8_t m_retries = 0;
        uint8_t m_max_retries = 0;
        void* m_callback_args = nullptr;
        wifi_lost_connect_cb m_callback = nullptr;
        EventGroupHandle_t m_events = nullptr;
    };
}