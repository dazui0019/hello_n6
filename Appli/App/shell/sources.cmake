target_sources(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}/shell.c"
    "${CMAKE_CURRENT_LIST_DIR}/shell_log_buffer.c"
    "${CMAKE_CURRENT_LIST_DIR}/port/shell_port.c"
    "${CMAKE_CURRENT_LIST_DIR}/cmd/cmd_led.c"
    "${CMAKE_CURRENT_LIST_DIR}/cmd/cmd_rtc.c"
    "${CMAKE_CURRENT_LIST_DIR}/cmd/cmd_sd.c"
    "${CMAKE_CURRENT_LIST_DIR}/cmd/cmd_fs.c"
    "${CMAKE_CURRENT_LIST_DIR}/cmd/cmd_listcmd.c"
    "${CMAKE_CURRENT_LIST_DIR}/cmd/cmd_clear.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/lwshell/lwshell/src/lwshell/lwshell.c"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/lwrb/lwrb/src/lwrb/lwrb.c"
)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    "${CMAKE_CURRENT_LIST_DIR}"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/lwshell/lwshell/src/include"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/lwshell/lwshell/src/include/lwshell"
    "${CMAKE_CURRENT_LIST_DIR}/../../../Libraries/lwrb/lwrb/src/include"
)
