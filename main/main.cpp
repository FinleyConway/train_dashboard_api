#include <sdkconfig.h>

#if CONFIG_DEVICE_ROLE_TRAIN
#include "app_train/train_device.hpp"
using device_type = train::train_device;
#elif CONFIG_DEVICE_ROLE_HUB
#include "app_hub/hub_device.hpp"
using device_type = train::hub_device;
#else
#error "No device role selected, check sdkconfig.defaults.<role>"
#endif

extern "C" void app_main(void) {
    static device_type device;
    device.run();
}
