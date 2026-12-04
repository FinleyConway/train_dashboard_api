#pragma once

#include <array>
#include <cstdint>
#include <cstring>

#include "esp_err.h"
#include "esp_now.h"
#include "esp_wifi.h"
#include "nvs_flash.h"

using mac_addr = std::array<uint8_t, ESP_NOW_ETH_ALEN>;

static constexpr uint8_t wifi_channel = 1;
static constexpr mac_addr broadcast_mac = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

static void wifi_init() {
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

static esp_err_t add_peer(const mac_addr& mac) {
    esp_now_peer_info_t peer {};
    std::memcpy(peer.peer_addr, mac.data(), mac.size());
    peer.channel = 0;         // use default channel
    peer.ifidx = WIFI_IF_STA; // send/recv over wifi
    peer.encrypt = false;     // dont need peer encryption 

    return esp_now_add_peer(&peer);
}