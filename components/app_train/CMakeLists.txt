idf_component_register(
    INCLUDE_DIRS
        "include"
        "include/app_train"
    REQUIRES networking messages state_machine rtos utils
)
