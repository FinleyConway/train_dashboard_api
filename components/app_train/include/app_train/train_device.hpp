#pragma once

#include "app_train/context.hpp"
#include "app_train/states/states.hpp"

namespace train {
    class train_device {
    public:
        void run() {
            s_task = xTaskGetCurrentTaskHandle();
            m_machine.on_transition_cb(on_transition);
            m_machine.transition_to<train::discovery_state>();

            constexpr TickType_t tick = pdMS_TO_TICKS(10);

            while (true) {
                const TickType_t wait = wants_update() ? tick : portMAX_DELAY;
                ulTaskNotifyTake(pdTRUE, wait);

                m_machine.update();
            }
        }

    private:
        static void on_transition() { xTaskNotifyGive(s_task); }

        bool wants_update() const {
            return m_machine.current_state_has_update() || m_machine.current_super_has_update();
        }

    private:
        context m_context;
        state_machine m_machine{ m_context };

        inline static TaskHandle_t s_task = nullptr;
    };
} // namespace train
