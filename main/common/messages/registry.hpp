#pragma once

#include <span>
#include <cstdint>
#include <cstring>

#include "common/messages/registry_types.hpp"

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
        
    public:
        template<message_type Message>
        constexpr payload_view create_message(Message&& data) const {
            static_assert(list::template contains<Message>(), "message not inside list");

            // set up payload
            payload payload{};
            payload_view view(payload.data(), payload.size());

            // write message id to front
            constexpr message_id id = list::template index<Message>();
            std::memcpy(view.data(), &id, sizeof(id)); 

            // offset message id to just give serialiser the actual object
            auto payload_view = view.subspan(sizeof(id));
            // serialise payload
            Message::serialise(payload_view, data);

            // return bytes for sending
            return payload;
        }

        template<message_type Message>
        constexpr Message get_message(payload_view payload) const {
            static_assert(list::template contains<Message>(), "message not inside list");
            
            return Message::deserialise(payload);
        }
        
        template<message_type Message>
        constexpr size_t packet_size() {
            static_assert(list::template contains<Message>(), "message not inside list");
                
            return sizeof(message_id) + Message::payload_size();
        }
    };
}