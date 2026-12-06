#include "state_machine/states/wifi_start_state.hpp"
#include "state_machine/train_states.hpp"

static train::machine_contxt g_context;
static train::train_machine g_machine { g_context };

extern "C" void app_main(void) {
    g_machine.transition_to<train::wifi_start_state>();
}
