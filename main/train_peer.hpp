#pragma once

#include "esp_log.h"
#include "esp_mac.h"

#include "common/common.hpp"

static void on_sent_train(const wifi_tx_info_t* info, esp_now_send_status_t status) {
    ESP_LOGI("train", "send status: %s", status == ESP_NOW_SEND_SUCCESS ? "OK" : "FAIL");
}

static void on_recv_train(const esp_now_recv_info_t* info, const uint8_t* data, int len) {
    ESP_LOGI(
        "traub", 
        "reply from hub " MACSTR ": %s",
        MAC2STR(info->src_addr)
    );
}

inline void train_main() {
    wifi_init();

    ESP_ERROR_CHECK(esp_now_init());
    ESP_ERROR_CHECK(esp_now_register_send_cb(on_sent_train));
    ESP_ERROR_CHECK(esp_now_register_recv_cb(on_recv_train));
    ESP_ERROR_CHECK(add_peer(broadcast_mac)); // the only peer the train needs

    while (true) {
        int x = 69;
        
        esp_err_t err = esp_now_send(broadcast_mac.data(), reinterpret_cast<uint8_t *>(&x), sizeof(x));

        if (err != ESP_OK) {
            ESP_LOGE("train", "send failed: %s", esp_err_to_name(err));
        }

        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}