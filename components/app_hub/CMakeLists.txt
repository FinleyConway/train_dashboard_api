idf_component_register(
    SRCS "hub_devices.cpp"
    INCLUDE_DIRS
        "include"
        "include/app_hub"
    REQUIRES networking messages state_machine rtos utils
)
