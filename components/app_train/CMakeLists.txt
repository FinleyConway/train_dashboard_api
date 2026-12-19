idf_component_register(
    SRCS "train_device.cpp"
    INCLUDE_DIRS
        "include"
        "include/app_train"
    REQUIRES networking messages state_machine rtos utils
)
