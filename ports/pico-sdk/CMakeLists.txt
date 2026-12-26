# rpspinel: Ruby compiled by Spinel, on FreeRTOS and the Pico SDK, for the
# RP2350. rake build runs this in the image, which sets PICO_SDK_PATH,
# FREERTOS_KERNEL_PATH and SPINEL_DIR.
cmake_minimum_required(VERSION 3.24)

set(MSPINEL_BOARD pico2 CACHE STRING "The board: a directory of boards/")
file(READ ${CMAKE_CURRENT_LIST_DIR}/../../boards/${MSPINEL_BOARD}/board.json board)
string(JSON pico_board GET "${board}" pico_board)
set(PICO_BOARD ${pico_board} CACHE STRING "The Pico SDK's name of it" FORCE)
option(MSPINEL_STACK_CHECK "Raise SystemStackError before a Ruby task's stack runs out" ON)
option(MSPINEL_USB_CONSOLE "Put the console on USB (CDC) as well as on UART0" ON)
option(MSPINEL_TEST_MARKERS "Mark where the Ruby program's output starts and ends (rake test:sim)" OFF)
set(MSPINEL_HOSTNAME rpspinel CACHE STRING "The host name DHCP and Socket.gethostname give")

if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
# picolibc rather than newlib: what its calls keep (errno and the rest) is
# thread-local, so two programs can be in the C library at once, on two
# cores. newlib as distributed keeps one struct for the whole process.
set(PICO_CLIB picolibc CACHE INTERNAL "")

include($ENV{PICO_SDK_PATH}/external/pico_sdk_import.cmake)
project(rpspinel C CXX ASM)
set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
add_compile_options(--specs=picolibc.specs)
add_link_options(--specs=picolibc.specs)

if(NOT PICO_RP2350 AND NOT PICO_PLATFORM MATCHES "^rp2350")
  message(FATAL_ERROR "PICO_BOARD=${PICO_BOARD} is not an RP2350 board")
endif()

pico_sdk_init()
set(FREERTOS_KERNEL_PATH $ENV{FREERTOS_KERNEL_PATH})
set(FREERTOS_CONFIG_FILE_DIRECTORY ${CMAKE_CURRENT_LIST_DIR}/spinel/config)
add_subdirectory($ENV{FREERTOS_KERNEL_PATH}/portable/ThirdParty/Community-Supported-Ports/GCC/RP2350_ARM_NTZ freertos)

add_subdirectory(spinel)
add_subdirectory(main)
