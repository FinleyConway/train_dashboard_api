#pragma once

#include "messages/serialiser/reader.hpp"
#include "messages/serialiser/writer.hpp"
#include "messages/types/registry_types.hpp"

#include <array>
#include <cstdint>
#include <cstring>
#include <esp_now.h> // annoying to include?
#include <optional>
#include <span>

namespace train {
    // check if message_list was given to message_registry
    template<typename>
    struct is_message_list_t : std::false_type {};
    template<typename... Messages>
    struct is_message_list_t<message_list<Messages...>> : std::true_type {};
    template<typename List>
    concept is_message_list = is_message_list_t<List>::value;

    // make it so message_registry can provide a list of messages
    template<typename Meta, is_message_list List>
    class message_registry;

    template<typename Meta, message_type... Messages>
    class message_registry<Meta, message_list<Messages...>> {
    public:
        using list = message_list<Messages...>;
        using payload = std::array<uint8_t, list::max_payload()>;
        using payload_view = std::span<const uint8_t>;

        static_assert(list::max_payload() + 1 <= ESP_NOW_MAX_DATA_LEN, "message too large for ESP-NOW");

    public:
        template<message_type Message>
        static constexpr std::optional<payload> create_message(const Message& message) {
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

        static constexpr std::optional<message_id> get_message_id(payload_view payload) {
            reader reader(payload);
            auto id = reader.read<message_id>();

            if (!reader.error()) {
                return id;
            }

            return std::nullopt;
        }

        bool dispatch(message_id id, payload_view payload, Meta meta) const {
            if (id >= m_callbacks.size()) {
                return false;
            }

            const auto& callback = m_callbacks[id];

            if (callback.invoke == nullptr) {
                return false; // nothing to call
            }
            if (payload.size() < sizeof(message_id)) {
                return false; // no message id
            }
            if (payload.size() - sizeof(message_id) != callback.size) {
                return false; // byte mismatch
            }

            callback.invoke(payload_view{ payload.data() + sizeof(message_id), callback.size }, callback.ctx, meta);

            return true;
        }

        template<message_type Message, auto Fn>
        void register_callback(void* args = nullptr) {
            static_assert(list::template contains<Message>(), "message not inside list");

            auto& callback = m_callbacks[list::template index<Message>()];
            callback.size = list::template payload_size_of<Message>();
            callback.ctx = args;
            callback.invoke = [](payload_view view, void* ctx, Meta meta) {
                if (auto msg = deserialise_message<Message>(reader(view))) {
                    Fn(*msg, ctx, meta);
                }
            };
        }

        template<message_type Message>
        static constexpr size_t packet_size() {
            static_assert(list::template contains<Message>(), "message not inside list");

            return sizeof(message_id) + list::template payload_size_of<Message>();
        }

    private:
        template<message_type Message>
        static constexpr bool serialise_message(writer w, const Message& m) {
            if constexpr (serialisable_message<Message>) {
                return Message::serialise(w, m);
            }
            else {
                return !w.error(); // nothing to write
            }
        }

        template<message_type Message>
        static constexpr std::optional<Message> deserialise_message(reader r) {
            if constexpr (serialisable_message<Message>) {
                return Message::deserialise(r);
            }
            else {
                return r.error() ? std::nullopt : std::make_optional<Message>();
            }
        }

    private:
        struct callback {
            void (*invoke)(payload_view, void*, Meta) = nullptr;
            void* ctx = nullptr;
            size_t size = 0;
        };

    private:
        std::array<callback, list::size> m_callbacks;
    };
} // namespace train
