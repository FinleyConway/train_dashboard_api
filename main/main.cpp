#include "state_machine/states/discovery_state.hpp"
#include "state_machine/train_states.hpp"

static train::machine_contxt g_context;
static train::train_machine g_machine { g_context };
static TaskHandle_t g_task;

static void on_transition() {
    xTaskNotifyGive(g_task); 
}

static bool wants_update() {
    return g_machine.current_state_has_update() || g_machine.current_super_has_update();
}

extern "C" void app_main(void) {
    g_task = xTaskGetCurrentTaskHandle();
    g_machine.transition_to<train::discovery_state>();
    g_machine.on_transition_cb(on_transition);

    constexpr TickType_t tick = pdMS_TO_TICKS(10);
    
    while (true) {
        const TickType_t wait = wants_update() ? tick : portMAX_DELAY;
        ulTaskNotifyTake(pdTRUE, wait);

        g_machine.update();           
    }
}
