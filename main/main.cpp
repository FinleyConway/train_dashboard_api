#include <freertos/FreeRTOS.h>
#include <sdkconfig.h>

#if CONFIG_DEVICE_ROLE_TRAIN
#include "state_machine/train_states/train_states.hpp"
#elif CONFIG_DEVICE_ROLE_HUB
#include "state_machine/hub_states/hub_states.hpp"
#endif

static train::machine_context g_context;

#if CONFIG_DEVICE_ROLE_TRAIN
static train::train_machine g_machine{ g_context };
#elif CONFIG_DEVICE_ROLE_HUB
static train::hub_machine g_machine{ g_context };
#endif
static TaskHandle_t g_task;

static void on_transition() {
    xTaskNotifyGive(g_task);
}

static bool wants_update() {
    return g_machine.current_state_has_update() || g_machine.current_super_has_update();
}

extern "C" void app_main(void) {
    g_task = xTaskGetCurrentTaskHandle();
#if CONFIG_DEVICE_ROLE_TRAIN
    g_machine.transition_to<train::discovery_state>();
#elif CONFIG_DEVICE_ROLE_HUB
    g_machine.transition_to<train::acknowledge_state>();
#endif
    g_machine.on_transition_cb(on_transition);

    constexpr TickType_t tick = pdMS_TO_TICKS(10);

    while (true) {
        const TickType_t wait = wants_update() ? tick : portMAX_DELAY;
        ulTaskNotifyTake(pdTRUE, wait);

        g_machine.update();
    }
}
