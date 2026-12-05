#pragma once

#include <span>
#include <cstdint>
#include <cstring>

#include "common/messages/serialise_types.hpp"

namespace train {
    class writer {
    public:
        explicit writer(std::span<uint8_t> data) : m_data(data) {}

    public:
        template<primitive_type T>
        void write(const T& value) {
            // have we failed or went out of bounds?
            if (!m_ok || m_data.size() < sizeof(T)) {
                m_ok = false;

                return;
            } 

            // copy the value into the view and offset to the next value
            std::memcpy(m_data.data(), &value, sizeof(T));
            m_data = m_data.subspan(sizeof(T)); 
        }

        bool error() const {
            return !m_ok || !m_data.empty(); 
        }
        
    private:
        std::span<uint8_t> m_data;
        bool m_ok = true;
    };
}