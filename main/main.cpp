#include "hub_peer.hpp"
#include "train_peer.hpp"

extern "C" void app_main(void) {
    constexpr bool is_hub = true;

    if constexpr (!is_hub) {
        hub_main();
    }
    else {
        train_main();
    }
}
