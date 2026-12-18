idf_component_register(
    INCLUDE_DIRS
        "include"
        "include/app_hub"
    REQUIRES networking messages state_machine rtos utils
)
