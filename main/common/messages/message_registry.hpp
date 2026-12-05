#pragma once

#include <span>
#include <cstdint>
#include <cstring>
#include <optional>

#include <esp_now.h> // annoying to include?

#include "common/messages/serialiser/writer.hpp"
#include "common/messages/serialiser/reader.hpp"
#include "common/messages/types//registry_types.hpp"

namespace train {
    // check if message_list was given to message_registry
    template<typename> struct is_message_list_t : std::false_type {};
    template<typename... Messages> struct is_message_list_t<message_list<Messages...>> : std::true_type {};
    template<typename List> concept is_message_list = is_message_list_t<List>::value;

    // make it so message_registry can provide a list of messages
    template<is_message_list List>
    class message_registry;
    
    template<message_type... Messages>
    class message_registry<message_list<Messages...>> {
    public:
        using list = message_list<Messages...>;
        using payload = std::array<uint8_t, list::max_payload()>;
        using payload_view = std::span<uint8_t, list::max_payload()>;

        static_assert(list::max_payload() + 1 <= ESP_NOW_MAX_DATA_LEN, "message too large for ESP-NOW");
        
    public:
        template<message_type Message>
        constexpr std::optional<payload> create_message(const Message& message) const {
            static_assert(list::template contains<Message>(), "message not inside list");

            // set up payload
            payload payload{};
            writer writer({ payload.data(), payload.size() });
            
            // write message id to front
            writer.write(list::template index<Message>());

            // try serialising payload
            if (serialise_message(writer, message)) {
                // return payload if no issues occurred
                return payload;
            }

            // failed to create payload
            return std::nullopt;
        }

        template<message_type Message>
        constexpr std::optional<Message> get_message(payload_view payload) const {
            static_assert(list::template contains<Message>(), "message not inside list");

            // offset span to get the message since we wrote id to front 
            // and then try to return an protential message
            return deserialise_message<Message>(
                reader(payload.subspan(sizeof(message_id))
            ));
        }
        
        template<message_type Message>
        constexpr size_t packet_size() {
            static_assert(list::template contains<Message>(), "message not inside list");
                
            return sizeof(message_id) + Message::payload_size();
        }

    private:
        template<message_type Message>
        static bool serialise_message(writer& w, const Message& m) {
            if constexpr (serialisable_message<Message>) { 
                return Message::serialise(w, m);
            }
            else {                                         
                return !w.error();   // nothing to write
            }
        }
    
        template<message_type Message>
        static std::optional<Message> deserialise_message(reader& r) {
            if constexpr (serialisable_message<Message>) { 
                return Message::deserialise(r);
            }
            else {                                     
                return r.error() ? std::nullopt : Message{};
            }
        }
    };
}