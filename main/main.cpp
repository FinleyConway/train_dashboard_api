#include <esp_log.h>

#include "common/messages/registry.hpp"

using namespace train;

struct test {
    static void serialise(std::span<uint8_t> out, const test& test) {
        
    }

    static test deserialise(std::span<const uint8_t> in) {
        return {};
    }

    static constexpr size_t payload_size() {
        return 0;
    }
};

using messages = train::message_list<test>;

extern "C" void app_main(void) {
    train::message_registry<messages> registry;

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
