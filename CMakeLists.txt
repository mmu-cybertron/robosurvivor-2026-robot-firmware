cmake_minimum_required(VERSION 3.27)

project(
  robosurvivor_2026_robot_firmware
  VERSION 0.1.0
  LANGUAGES C ASM
)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(ROBOSURVIVOR_ENABLE_WARNINGS_AS_ERRORS "Treat warnings as errors for handwritten code." ON)
option(ROBOSURVIVOR_ENABLE_FIRMWARE_TARGET "Build the STM32 firmware image target." ON)
option(ROBOSURVIVOR_ENABLE_HOST_TESTS "Build host-side tests." ON)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
include(CompilerWarnings)

set(ROBOSURVIVOR_APP_INCLUDE_DIRS
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/generated/plans"
)

file(GLOB_RECURSE ROBOSURVIVOR_APP_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/firmware/*.c")

if(ROBOSURVIVOR_APP_SOURCES)
  add_library(robosurvivor_app STATIC ${ROBOSURVIVOR_APP_SOURCES})
  robosurvivor_apply_warnings(robosurvivor_app)
else()
  add_library(robosurvivor_app INTERFACE)
endif()
target_include_directories(robosurvivor_app
  PUBLIC
    ${ROBOSURVIVOR_APP_INCLUDE_DIRS}
)

file(GLOB ROBOSURVIVOR_GENERATED_PLAN_SOURCES CONFIGURE_DEPENDS
     "${CMAKE_CURRENT_SOURCE_DIR}/generated/plans/*.c")

add_library(robosurvivor_generated_plans STATIC ${ROBOSURVIVOR_GENERATED_PLAN_SOURCES})
target_include_directories(robosurvivor_generated_plans
  PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/generated/plans"
)

if(ROBOSURVIVOR_ENABLE_FIRMWARE_TARGET AND CMAKE_CROSSCOMPILING)
  set(BOARD_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/generated/cubemx/robosurvivor_main_board")
  file(GLOB ROBOSURVIVOR_CUBEMX_CORE_SOURCES CONFIGURE_DEPENDS
       "${BOARD_ROOT}/Core/Src/*.c")
  file(GLOB ROBOSURVIVOR_CUBEMX_HAL_SOURCES CONFIGURE_DEPENDS
       "${BOARD_ROOT}/Drivers/STM32F4xx_HAL_Driver/Src/*.c")
  add_executable(
    robosurvivor_firmware.elf
    ${ROBOSURVIVOR_CUBEMX_CORE_SOURCES}
    ${ROBOSURVIVOR_CUBEMX_HAL_SOURCES}
    "${BOARD_ROOT}/Startup/startup_stm32f401retx.s"
  )
  target_include_directories(robosurvivor_firmware.elf
    PRIVATE
      "${BOARD_ROOT}/Core/Inc"
      "${BOARD_ROOT}/Drivers/STM32F4xx_HAL_Driver/Inc"
      "${BOARD_ROOT}/Drivers/STM32F4xx_HAL_Driver/Inc/Legacy"
      "${BOARD_ROOT}/Drivers/CMSIS/Device/ST/STM32F4xx/Include"
      "${BOARD_ROOT}/Drivers/CMSIS/Include"
      "${CMAKE_CURRENT_SOURCE_DIR}/include"
      "${CMAKE_CURRENT_SOURCE_DIR}/generated/plans"
  )
  target_compile_definitions(
    robosurvivor_firmware.elf
    PRIVATE
      USE_HAL_DRIVER
      STM32F401xE
  )
  target_link_libraries(
    robosurvivor_firmware.elf
    PRIVATE
      robosurvivor_app
      robosurvivor_generated_plans
  )
  target_link_options(
    robosurvivor_firmware.elf
    PRIVATE
      "-T${BOARD_ROOT}/STM32F401RETX_FLASH.ld"
      "-Wl,-Map=${CMAKE_BINARY_DIR}/robosurvivor_firmware.map"
      "-specs=nano.specs"
      "-specs=nosys.specs"
      "-Wl,--gc-sections"
  )

  find_program(CMAKE_OBJCOPY arm-none-eabi-objcopy REQUIRED)

  add_custom_command(
    TARGET robosurvivor_firmware.elf
    POST_BUILD
    COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:robosurvivor_firmware.elf> "${CMAKE_BINARY_DIR}/robosurvivor_firmware.hex"
    COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:robosurvivor_firmware.elf> "${CMAKE_BINARY_DIR}/robosurvivor_firmware.bin"
    VERBATIM
  )
endif()

if(ROBOSURVIVOR_ENABLE_HOST_TESTS AND NOT CMAKE_CROSSCOMPILING)
  enable_testing()
  file(GLOB_RECURSE ROBOSURVIVOR_HOST_TEST_SOURCES CONFIGURE_DEPENDS
       "${CMAKE_CURRENT_SOURCE_DIR}/tests/host/*.c")
  if(ROBOSURVIVOR_HOST_TEST_SOURCES)
    add_executable(robosurvivor_host_tests ${ROBOSURVIVOR_HOST_TEST_SOURCES})
    target_include_directories(robosurvivor_host_tests
      PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/firmware"
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/generated/plans"
    )
    target_link_libraries(
      robosurvivor_host_tests
      PRIVATE
        robosurvivor_app
        robosurvivor_generated_plans
    )
    robosurvivor_apply_warnings(robosurvivor_host_tests)
    add_test(NAME robosurvivor_host_tests COMMAND robosurvivor_host_tests)
  endif()

  add_executable(
    robosurvivor_host_debug_runner
    "${CMAKE_CURRENT_SOURCE_DIR}/tools/host/debug_runner.c"
  )
  target_include_directories(robosurvivor_host_debug_runner
    PRIVATE
      "${CMAKE_CURRENT_SOURCE_DIR}/include"
      "${CMAKE_CURRENT_SOURCE_DIR}/generated/plans"
  )
  target_link_libraries(
    robosurvivor_host_debug_runner
    PRIVATE
      robosurvivor_app
      robosurvivor_generated_plans
  )
  robosurvivor_apply_warnings(robosurvivor_host_debug_runner)
endif()
