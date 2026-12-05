#include <esp_log.h>

#include "common/messages/registry.hpp"

struct test {
    int8_t level = 0;
    
    static bool serialise(train::writer writer, const test& test) {
        writer.write(test.level);
        
        return writer.error();
    }

    static std::optional<test> deserialise(train::reader reader) {
        test test {
            .level = reader.read<int8_t>()
        };

        if (reader.error()) return std::nullopt;
        
        return test;
    }

    static constexpr size_t payload_size() {
        return sizeof(int8_t);
    }
};

using messages = train::message_list<test>;

extern "C" void app_main(void) {
    train::message_registry<messages> registry;

    auto payload_opt = registry.create_message(test {
        .level = 69
    });

    if (auto payload = payload_opt.value(); !payload_opt) {
        // send payload
         ESP_LOGI("registry", "sending message");
        
        auto message_opt = registry.get_message<test>(payload);

        if (auto message = message_opt.value(); !message_opt) {
            ESP_LOGI("registry", "value: %d", message.level);
        }
    }
    else {
        // error trying to write message
        ESP_LOGE("registry", "failed to write message");
    }
    
    ESP_LOGI("registry", "Message size: %lu", registry.packet_size<test>());
    
//     constexpr bool is_hub = true;
// 
//     if constexpr (!is_hub) {
//         hub_main();
//     }
//     else {
//         train_main();
//     }
}
