#pragma once

#include <array>
#include <cstdint>
#include <algorithm>

namespace train {
    using mac_addr = std::array<uint8_t, 6>;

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

        bool is_valid() const {
            const bool all_zero = !(
                m_mac[0] | 
                m_mac[1] | 
                m_mac[2] | 
                m_mac[3] | 
                m_mac[4] | 
                m_mac[5]
            );

            return !all_zero;
        }

    private:
        mac_addr m_mac{};
    };
}
