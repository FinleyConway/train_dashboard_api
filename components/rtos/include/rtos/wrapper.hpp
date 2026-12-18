#pragma once

#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <memory>

namespace train::helper {
    struct rtos_deleter {
        void operator()(QueueDefinition* h) const noexcept { vQueueDelete(h); }
    };

    // works for queues and semaphores, both are QueueDefinition*
    using rtos_handle = std::unique_ptr<QueueDefinition, rtos_deleter>;

    inline rtos_handle create_handle(QueueHandle_t h) noexcept {
        return rtos_handle{ h };
    }
} // namespace train::helper
