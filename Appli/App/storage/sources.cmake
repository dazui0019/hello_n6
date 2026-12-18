target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/storage_eeprom.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/ee24/src/ee24.c"
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}/port/osal"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/ee24/src"
)
