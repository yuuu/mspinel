# The firmware: main.c, the Ruby programs' VMs and the packages' C
set(MSPINEL_PORT pico-sdk)
set(MSPINEL_MAIN "lib/main.rb" CACHE STRING "The Ruby program's entry point, absolute or relative to the repository")
set(MSPINEL_DEPS "" CACHE STRING "The directory the project's path dependencies are in, each at <name>/, or empty")
include(${CMAKE_CURRENT_LIST_DIR}/../../../core/cmake/programs.cmake)
set_source_files_properties(main.c ${MSPINEL_PACKAGE_C_SRCS} PROPERTIES COMPILE_OPTIONS "-Wall;-Wextra;-Wno-unused-parameter;-Wno-sign-compare")

add_executable(rpspinel main.c ${MSPINEL_FIRMWARE_SRCS})
target_include_directories(rpspinel PRIVATE ${MSPINEL_FIRMWARE_INCLUDES})
target_link_libraries(rpspinel PRIVATE spinel
  hardware_gpio hardware_i2c hardware_spi hardware_uart hardware_pwm hardware_pio hardware_flash
  hardware_watchdog hardware_clocks pico_flash pico_unique_id)
# the Wi-Fi chip of a "W" board, on lwIP's one async_context (port/net.h)
if(PICO_CYW43_SUPPORTED)
  target_link_libraries(rpspinel PRIVATE pico_cyw43_arch_lwip_sys_freertos)
  target_compile_definitions(rpspinel PRIVATE MSPINEL_HAS_WIFI=1)
endif()
# the compiler's own printf: picolibc's, which knows every format
pico_set_printf_implementation(rpspinel compiler)
pico_enable_stdio_uart(rpspinel 1)
if(MSPINEL_USB_CONSOLE)
  pico_enable_stdio_usb(rpspinel 1)
else()
  pico_enable_stdio_usb(rpspinel 0)
endif()
# C alone, but for the SDK's operator new: libstdc++, which g++ links
# first, brings maths of its own
set_target_properties(rpspinel PROPERTIES LINKER_LANGUAGE C)
pico_set_program_name(rpspinel "rpspinel")
pico_add_extra_outputs(rpspinel)

include(${MSPINEL_ROOT}/core/cmake/vms.cmake)
