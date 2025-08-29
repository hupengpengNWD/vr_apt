cmake_minimum_required(VERSION 3.22)

# Setup compiler settings
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

# Define the build type
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

# 自动获取项目名称
get_filename_component(PROJECT_NAME ${CMAKE_CURRENT_SOURCE_DIR} NAME)

# 验证目录名是否适合作为 CMake 项目名
if(PROJECT_NAME MATCHES "^[a-zA-Z][a-zA-Z0-9_-]*$")
    set(CMAKE_PROJECT_NAME ${PROJECT_NAME})
    message(STATUS "Project name: ${PROJECT_NAME}")
else()
    set(CMAKE_PROJECT_NAME my_free_rtos_test)
    message(WARNING "Invalid directory name, using default project name: my_free_rtos_test")
endif()

# Include toolchain file
include("cmake/gcc-arm-none-eabi.cmake")

# Enable compile command to ease indexing with e.g. clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

# Core project settings
project(${CMAKE_PROJECT_NAME})
message("Build type: " ${CMAKE_BUILD_TYPE})

# Enable CMake support for ASM and C languages
enable_language(C ASM)

# Create an executable object type
add_executable(${CMAKE_PROJECT_NAME})

# Add STM32CubeMX generated sources
add_subdirectory(cmake/third_party)

# Link directories setup
target_link_directories(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined library search paths
)

# Add sources to executable
target_sources(${CMAKE_PROJECT_NAME} PRIVATE

    Code/Driver/src/drv_gpio_output.c
    Code/Driver/src/drv_timer_countdown.c
    Code/Driver/src/drv_gpio_input.c
    Code/Driver/src/drv_uart_dma.c
    Code/Driver/src/drv_pwm_ch.c
    Code/Driver/src/drv_encoder.c
    Code/Driver/src/drv_pwm_hr_ch.c
    Code/Driver/src/drv_adc_tim_dma.c
    
    Code/Library/src/lib_gpio_output.c
    Code/Library/src/lib_soft_timer.c
    Code/Library/src/lib_gpio_input.c
    Code/Library/src/lib_uart_protocol.c
    Code/Library/src/lib_uart_log.c
    Code/Library/src/lib_uart_debug.c
    Code/Library/src/lib_pwm_mgr.c
    Code/Library/src/lib_encoder.c
    Code/Library/src/lib_pwm_hr_mgr.c
    Code/Library/src/lib_adc_tim_dma.c

    Code/Process/src/protector.c
    Code/Process/src/manual.c
    Code/Process/src/com.c
    Code/Process/src/motor.c
    Code/Process/src/maintain.c
    Code/Process/src/encoder.c
    Code/Process/src/bldc.c
    Code/Process/src/bms.c
    Code/Process/src/power.c

)

# Add include paths
target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    Code/Driver/inc
    Code/Library/inc
    Code/Process/inc
)

# Add project symbols (macros)
target_compile_definitions(${CMAKE_PROJECT_NAME} PRIVATE
    # Add user defined symbols
)

# Add compile options to suppress unused parameter warnings
target_compile_options(${CMAKE_PROJECT_NAME} PRIVATE
    -Wno-unused-parameter
)

# Add linked libraries
target_link_libraries(${CMAKE_PROJECT_NAME}
    stm32cubemx
    # Add user defined libraries
)

# Generate .bin file
add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${CMAKE_PROJECT_NAME}> ${CMAKE_BINARY_DIR}/${CMAKE_PROJECT_NAME}.bin
    COMMENT "Generating ${CMAKE_PROJECT_NAME}.bin"
)