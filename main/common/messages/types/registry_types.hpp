#pragma once

#include <limits>
#include <cstdint>
#include <cstddef>
#include <concepts>
#include <optional>
#include <algorithm>
#include <type_traits>

#include "common/messages/serialiser/reader.hpp"
#include "common/messages/serialiser/writer.hpp"

namespace train {
    template<typename Message>
    concept message_type = 
    requires(writer writer, reader reader, const Message& message) {
        { Message::serialise(writer, message) } -> std::same_as<bool>;
        { Message::deserialise(reader)        } -> std::same_as<std::optional<Message>>;
        { Message::payload_size()             } -> std::same_as<size_t>;
    
        // payload_size() must be usable at compile time
        typename std::integral_constant<size_t, Message::payload_size()>;
    };
    
    using message_id = uint8_t;
    
    template<message_type... Messages>
    struct message_list {
        static constexpr size_t size = sizeof...(Messages);
    
        static_assert(size <= std::numeric_limits<message_id>::max() + 1, "message id must fit in a message_id");
    
        template<message_type Message>
        static consteval message_id index() {
            constexpr size_t matches = (size_t{ std::is_same_v<Message, Messages> } + ...);
    
            static_assert(matches == 1, "type must appear exactly once in message_list");
    
            // for each element, true if it matches otherwise increment i and continue
            size_t i = 0;
            (void)((std::is_same_v<Message, Messages> || (i++, false)) || ...);
    
            return static_cast<message_id>(i);
        }
    
        template<message_type Message>
        static consteval bool contains() {
            return (std::is_same_v<Message, Messages> || ...);
        }
    
        static consteval size_t max_payload() {
            size_t max = 0;
            ((max = std::max(max, Messages::payload_size())), ...);
    
            return max + sizeof(message_id);
        }
    };
}