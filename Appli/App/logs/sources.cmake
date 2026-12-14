target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/log.c"
    "${CMAKE_CURRENT_LIST_DIR}/log_stress.c"
    "${CMAKE_CURRENT_LIST_DIR}/elog_port/elog_port.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/elog/elog.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/elog/elog_utils.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/elog/elog_buf.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/printf/printf.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/zephyr_cbprintf/cbprintf_packaged.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/zephyr_cbprintf/port/cbprintf_port.c"
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}/elog_port"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/elog"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/printf"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/zephyr_cbprintf"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/zephyr_cbprintf/port"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/zephyr_cbprintf/port/compat"
)
