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
    using message_id = uint8_t;
    
    // a message that provides its own serialisation
    template<typename Message>
    concept serialisable_message =
        requires(writer& w, reader& r, const Message& m) {
            { Message::serialise(w, m) } -> std::same_as<bool>;
            { Message::deserialise(r) }  -> std::same_as<std::optional<Message>>;
            { Message::payload_size() }  -> std::same_as<size_t>;
            typename std::integral_constant<size_t, Message::payload_size()>;
        };

    // a message with no fields just its id
    template<typename Message>
    concept empty_message =
        !serialisable_message<Message> &&
        std::is_empty_v<Message> &&
        std::is_default_constructible_v<Message>;
    
    template<typename Message>
    concept message_type = serialisable_message<Message> || empty_message<Message>;
    
    template<message_type... Messages>
    struct message_list {
    public:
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
            ((max = std::max(max, payload_size_of<Messages>())), ...);
    
            return max + sizeof(message_id);
        }

    private:
        template<message_type Message>
        static consteval size_t payload_size_of() {
            if constexpr (serialisable_message<Message>) {
                return Message::payload_size();
            }
            else {                                         
                return 0;
            }
        }
    };
}