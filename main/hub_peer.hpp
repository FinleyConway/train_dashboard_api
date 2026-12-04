#pragma once

#include "esp_log.h"
#include "esp_mac.h"
#include "esp_now.h"

#include "common/common.hpp"

static QueueHandle_t     reply_queue;
static SemaphoreHandle_t send_done;

static void on_sent(const wifi_tx_info_t* info, esp_now_send_status_t status) {
    ESP_LOGI(
        "hub", 
        "unicast to " MACSTR ": %s", MAC2STR(info->src_addr),
        status == ESP_NOW_SEND_SUCCESS ? "ACKed" : "no ACK"
    );

    xSemaphoreGive(send_done);
}

static void on_recv(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
    ESP_LOGI(
        "hub",
        "from " MACSTR " (rssi %d)",
        MAC2STR(info->src_addr), 
        info->rx_ctrl->rssi
    );

    mac_addr mac {};
    std::memcpy(mac.data(), info->src_addr, ESP_NOW_ETH_ALEN);
    
    xQueueSend(reply_queue, &mac, 0);
}

static void reply_task(void*) {
    mac_addr mac {};

    while (true) {
        xQueueReceive(reply_queue, &mac, portMAX_DELAY);

        // temp add train as peer
        esp_err_t err = add_peer(mac);

        if (err != ESP_OK && err != ESP_ERR_ESPNOW_EXIST) {
            ESP_LOGE("hub", "add_peer failed: %s", esp_err_to_name(err));
            continue;
        }

        // send reply as unicast
        int x = 420;
        err = esp_now_send(mac.data(), reinterpret_cast<uint8_t *>(&x), sizeof(x));

        // wait until the callback is finish then remove peer
        if (err == ESP_OK) {
            xSemaphoreTake(send_done, pdMS_TO_TICKS(500));
        } else {
            ESP_LOGE("hub", "send failed: %s", esp_err_to_name(err));
        }

        esp_now_del_peer(mac.data());
    }
}

inline void hub_main() {
    wifi_init();

    mac_addr mac;
    esp_read_mac(mac.data(), ESP_MAC_WIFI_STA);
    ESP_LOGI("hub", "hub MAC: " MACSTR, MAC2STR(mac));

    reply_queue = xQueueCreate(8, sizeof(mac_addr));
    send_done   = xSemaphoreCreateBinary();

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(on_sent));
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_recv));

    xTaskCreate(reply_task, "reply_task", 4096, nullptr, 5, nullptr);
}