target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/modbus_server.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus_map.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus_region.c"
    "${CMAKE_CURRENT_LIST_DIR}/modbus_entry.c"
    "${CMAKE_CURRENT_LIST_DIR}/port/modbus_port.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/lwrb/lwrb/src/lwrb/lwrb.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/nanoMODBUS/nanomodbus.c"
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}/port"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/lwrb/lwrb/src/include"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/nanoMODBUS"
)
