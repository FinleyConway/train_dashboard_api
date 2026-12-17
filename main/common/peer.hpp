#pragma once

#include <array>
#include <cstdint>
#include <algorithm>

#include <esp_now.h>

namespace train {
    using mac_addr = std::array<uint8_t, ESP_NOW_ETH_ALEN>;

    class peer {
    public:
        peer() = default;

        explicit peer(const mac_addr& mac) : m_mac(mac) {}

        explicit peer(const uint8_t* mac) {
            std::copy_n(mac, m_mac.size(), m_mac.begin());
        }

    public:
        static constexpr peer broadcaster() {
            return peer({ 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF });
        }

        const mac_addr& mac() const { return m_mac; }

    private:
        mac_addr m_mac{};
    };
}
