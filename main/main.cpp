#include <esp_log.h>

#include "common/messages/message_registry.hpp"

struct test {
    int8_t level;
    
    static bool serialise(train::writer writer, const test& test) {
        writer.write(test.level);
        
        return !writer.error();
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

    test t {
        .level = 69
    };
    
    if (auto payload = registry.create_message(t)) {
        ESP_LOGI("registry", "sending message");

        if (auto message = registry.get_message<test>(*payload)) {
            ESP_LOGI("registry", "value: %d", (unsigned)message->level);
        }
    }
    else {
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
