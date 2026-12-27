# The firmware: main.c, the Ruby programs' VMs and the packages' C
set(MAIN_REQUIRES spinel esp_driver_gpio esp_driver_uart esp_driver_i2c esp_driver_ledc
    esp_driver_spi esp_driver_pcnt nvs_flash heap esp_hw_support esp_system
    esp_netif esp_event esp_wifi esp_eth mbedtls)
if(CMAKE_BUILD_EARLY_EXPANSION)
  idf_component_register(PRIV_REQUIRES ${MAIN_REQUIRES})
  return()
endif()

set(MSPINEL_PORT esp-idf)
set(MSPINEL_BOARD xiao_esp32s3 CACHE STRING "The board: a directory of boards/")
set(MSPINEL_MAIN "lib/main.rb" CACHE STRING "The Ruby program's entry point, absolute or relative to the repository")
set(MSPINEL_DEPS "" CACHE STRING "The directory the project's path dependencies are in, each at <name>/, or empty")
include(${CMAKE_CURRENT_LIST_DIR}/../../../core/cmake/programs.cmake)

idf_component_register(SRCS main.c ${MSPINEL_FIRMWARE_SRCS}
                       PRIV_INCLUDE_DIRS ${MSPINEL_FIRMWARE_INCLUDES}
                       PRIV_REQUIRES ${MAIN_REQUIRES})

# esp_wifi and wpa_supplicant include each other's private headers, and
# ESP-IDF's own check, the only reader of this property by now, warns of it
foreach(component esp_wifi wpa_supplicant)
  idf_component_set_property(${component} PRIV_INCLUDE_DIRS "")
endforeach()

set(MSPINEL_STACK_CHECK ${CONFIG_MSPINEL_STACK_CHECK})
# ahead of ESP-IDF's own stdio_ext.h, as for the runtime
set(MSPINEL_VM_INCLUDES ${CMAKE_CURRENT_LIST_DIR}/../components/spinel/port $ENV{SPINEL_DIR}/lib/newlib)
include(${MSPINEL_ROOT}/core/cmake/vms.cmake)
