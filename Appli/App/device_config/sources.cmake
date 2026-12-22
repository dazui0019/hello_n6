target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/charge_config_server.c"
    "${CMAKE_CURRENT_LIST_DIR}/charge_config_server_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/charge_config_system_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/conf_mb_server.c"
    "${CMAKE_CURRENT_LIST_DIR}/charge_config_system.c"
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}/port"
    "${CMAKE_CURRENT_LIST_DIR}/../modbus"
)
