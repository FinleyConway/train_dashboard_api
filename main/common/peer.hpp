#pragma once

#include <span>
#include <array>
#include <cstdint>
#include <cstring>
#include <optional>

#include <esp_log.h>
#include <esp_err.h>
#include <esp_now.h>

namespace train {
    using mac_addr = std::array<uint8_t, ESP_NOW_ETH_ALEN>;
    
    class peer {
    public:
        static std::optional<peer> create(const mac_addr& mac) {
            if (esp_now_is_peer_exist(mac.data())) {
                ESP_LOGW(c_tag, "creating a peer that already exists");

                return std::nullopt;
            }

            esp_err_t err = add_peer(mac);
            if (err != ESP_OK) {
                ESP_LOGW(c_tag, "add peer failed: %s", esp_err_to_name(err));

                return std::nullopt;
            }

            return peer(mac);
        }

        ~peer() {
            if (esp_now_is_peer_exist(m_mac.data())) {
                esp_now_del_peer(m_mac.data());
            }
        }

        peer(const peer&) = delete;
        peer& operator=(const peer&) = delete;

        peer(peer&&) = default;
        peer& operator=(peer&&) = default;
        
    public:
        static constexpr mac_addr broadcast_mac = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
        
        bool send_message(std::span<uint8_t> payload) {
            esp_err_t err = esp_now_send(m_mac.data(), payload.data(), payload.size());
            if (err != ESP_OK) {
                ESP_LOGE(c_tag, "send failed: %s", esp_err_to_name(err));
                return false;
            }

            return true;
        }

        const mac_addr& mac() const {
            return m_mac;
        }
        
    private:
        static esp_err_t add_peer(const mac_addr& mac) {
            esp_now_peer_info_t peer{};
            std::memcpy(peer.peer_addr, mac.data(), mac.size());
            peer.channel = 0;         // use default channel
            peer.ifidx = WIFI_IF_STA; // send/recv over wifi
            peer.encrypt = false;     // dont need peer encryption 
        
            return esp_now_add_peer(&peer);
        }

    private:
        explicit peer(const mac_addr& mac_addr) : m_mac(mac_addr) {
        }
        
    private:
        static constexpr const char* c_tag = "peer";
        
        mac_addr m_mac{};
    };
}