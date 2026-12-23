# RAM 配置、初始化和快照不依赖 Modbus。
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/charge_config_tables.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_system.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_server.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_network.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_ocpp.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_charging.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_electrical.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_billing.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_hmi.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_pos.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_boot.c"
    "${CMAKE_CURRENT_LIST_DIR}/config/charge_config_record.c"
)

# Modbus 适配层
target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/modbus/conf_mb_server.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_mb_common.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_system_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_server_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_network_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_ocpp_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_charging_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_electrical_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_billing_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_hmi_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_pos_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_boot_mb.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus/charge_config_record_mb.c"
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}/config"
    "${CMAKE_CURRENT_LIST_DIR}/modbus"
    "${CMAKE_CURRENT_LIST_DIR}/../modbus"
)
