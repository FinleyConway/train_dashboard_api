#pragma once

#include <array>
#include <cstdint>

#include <esp_now.h>

namespace train {
    using mac_addr = std::array<uint8_t, ESP_NOW_ETH_ALEN>;

    class transport;
    
    class peer {
    public:
        peer() = default;
        
    public:
        static constexpr mac_addr broadcast_mac = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
        
        const mac_addr& mac() const { return m_mac; }
    
    private:
        friend class transport;
        
        explicit peer(const mac_addr& mac) : m_mac(mac) {}

    private:
        mac_addr m_mac{};
    };
}
