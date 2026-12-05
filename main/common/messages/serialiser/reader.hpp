#pragma once

#include <span>
#include <cstdint>
#include <cstring>

#include "common/messages/types/serialise_types.hpp"

namespace train { 
    class reader {
    public:
        explicit reader(std::span<const uint8_t> data) : m_data(data) {}

    public:
        template<primitive_type T>
        T read() {
            T value{};

            // have we failed or went out of bounds?
            if (!m_ok || m_data.size() < sizeof(T)) {
                m_ok = false;
                
                return value;
            }

            // read the value from the view and offset to the next value
            std::memcpy(&value, m_data.data(), sizeof(T));
            m_data = m_data.subspan(sizeof(T));
            
            return value;
        }

        bool error() const {
            return !m_ok || !m_data.empty(); 
        }
        
    private:
        std::span<const uint8_t> m_data;
        bool m_ok = true;
    };
}