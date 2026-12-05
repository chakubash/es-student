cmake_minimum_required(VERSION 3.15)

set(PICO_BOARD pico)
set(PICO_PLATFORM rp2040)
include(pico_sdk_import.cmake)

project(231_firmware_template)
pico_sdk_init()

add_compile_options(-Wall)

add_subdirectory(../libs ${CMAKE_BINARY_DIR}/libs)

option(PROFILING_ENABLED "Measure execution time of firmware tasks" ON)
if(PROFILING_ENABLED)
    target_compile_definitions(profiling PUBLIC PROFILING_ENABLED=1)
else()
    target_compile_definitions(profiling PUBLIC PROFILING_ENABLED=0)
endif()

add_executable(${PROJECT_NAME}
    main.c
    platform/platform.c
    logic/api/api.c
    logic/api/api-callbacks.c
    logic/led-task/led-task.c
    logic/button-task/button-task.c
    logic/pi-task/pi-task.c
)
target_include_directories(${PROJECT_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/logic
)
target_link_libraries(${PROJECT_NAME} stdio_text_protocol systime profiling device logging pico_stdlib)

pico_enable_stdio_usb(${PROJECT_NAME} 1)
pico_enable_stdio_uart(${PROJECT_NAME} 0)
pico_add_extra_outputs(${PROJECT_NAME})
