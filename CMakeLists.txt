cmake_minimum_required(VERSION 3.16)

set(PROJ_NAME BajaSTMTemplate)
set(TARGET_NAME baja_ecu)

set(STM32_CMAKE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/external/stm32-cmake/cmake")
set(CMAKE_TOOLCHAIN_FILE "${STM32_CMAKE_DIR}/stm32_gcc.cmake")


project(${PROJ_NAME} C CXX ASM)
set(CMAKE_INCLUDE_CURRENT_DIR TRUE)

stm32_fetch_cmsis(F1)
stm32_fetch_hal(F1)

include(FetchContent)
FetchContent_Declare(
    freertos_kernel
    GIT_REPOSITORY https://github.com/FreeRTOS/FreeRTOS-Kernel.git
    GIT_TAG        V11.1.0
    GIT_SHALLOW    TRUE
    SOURCE_SUBDIR  __no_sub_dir__
)
FetchContent_MakeAvailable(freertos_kernel)
set(FREERTOS_PATH "${freertos_kernel_SOURCE_DIR}")

find_package(CMSIS COMPONENTS STM32F103C8 REQUIRED)
find_package(HAL COMPONENTS STM32F1  REQUIRED)
find_package(FreeRTOS COMPONENTS ARM_CM3 REQUIRED)

set(PROJECT_SOURCES
    bsp/board.cpp
    app/main.cpp
)


add_executable(${TARGET_NAME} ${PROJECT_SOURCES})
target_include_directories(${TARGET_NAME} PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/config
)

target_link_libraries(${TARGET_NAME} PRIVATE 
    CMSIS::STM32::F103C8 
    HAL::STM32::F1::RCC
    HAL::STM32::F1::RCCEx
    HAL::STM32::F1::GPIO
    HAL::STM32::F1::CAN
    HAL::STM32::F1::ADC
    HAL::STM32::F1::CORTEX
    HAL::STM32::F1::IWDG
    FreeRTOS::ARM_CM3
    FreeRTOS::Heap::4
    STM32::Nano
    STM32::NoSys
)
stm32_generate_binary_file(${TARGET_NAME})
stm32_print_size_of_target(${TARGET_NAME})

find_program(OPENOCD openocd)
find_program(ST_FLASH st-flash)

set(OPENOCD_INTERFACE "interface/cmsis-dap.cfg" CACHE STRING "OpenOCD interface config")
set(OPENOCD_TARGET "target/stm32f1x.cfg" CACHE STRING "OpenOCD target config")

if(OPENOCD)
    add_custom_target(flash
        COMMAND ${OPENOCD}
            -f ${OPENOCD_INTERFACE}
            -c "transport select swd"
            -f ${OPENOCD_TARGET}
            -c "adapter speed 4000"
            -c "program $<TARGET_FILE:${TARGET_NAME}> verify reset exit"
        DEPENDS ${TARGET_NAME}
        USES_TERMINAL
        COMMENT "Flashing ${TARGET_NAME}.elf via OpenOCD (${OPENOCD_INTERFACE})"
    )
elseif(ST_FLASH)
    add_custom_target(flash
        COMMAND ${ST_FLASH} --reset write "${CMAKE_CURRENT_BINARY_DIR}/${TARGET_NAME}.bin" 0x08000000
        DEPENDS ${TARGET_NAME}
        USES_TERMINAL
        COMMENT "Flashing ${TARGET_NAME}.bin via st-flash"
    )
else()
    message(STATUS "Neither openocd nor st-flash found; 'flash' target disabled")
endif()
