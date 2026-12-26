# Spinel on ESP-IDF: its runtime compiled from the Spinel checkout at
# $SPINEL_DIR for the ESP-IDF target, and core's VMs that run programs on
# it. What ESP-IDF lacks comes from Spinel's lib/newlib headers (a newlib or
# picolibc board's), and what is ESP-IDF's own from port/ ahead of them.
include(${CMAKE_CURRENT_LIST_DIR}/../../../../core/cmake/runtime.cmake)
# Searched in this order before the toolchain's headers, each of which
# reads the next one's (#include_next)
set(SPINEL_PORT_INCLUDES port ${SPINEL_LIB}/newlib)

# The component itself: what stands in for the C library (one for the whole
# firmware, shared by every VM), mspinel_os.h, and core's table of VMs.
# WHOLE_ARCHIVE: its poll replaces ESP-IDF's.
idf_component_register(SRCS port/sp_esp.c port/os.c ${MSPINEL_CORE_SRCS}
                       INCLUDE_DIRS ${SPINEL_PORT_INCLUDES} ${MSPINEL_CORE_INCLUDE} ${SPINEL_LIB}
                       PRIV_INCLUDE_DIRS ${SPINEL_RT_INCLUDES}
                       REQUIRES pthread lwip esp_netif esp_hw_support heap esp_timer vfs
                       WHOLE_ARCHIVE)
list(APPEND SPINEL_DEFS -include sp_esp_config.h)
target_compile_options(${COMPONENT_LIB} PUBLIC ${SPINEL_DEFS})
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -Wno-all -w)
target_compile_definitions(${COMPONENT_LIB} PUBLIC
  $<$<BOOL:${CONFIG_MSPINEL_STACK_CHECK}>:MSPINEL_STACK_CHECK=1>
  $<$<BOOL:${CONFIG_MSPINEL_TEST_MARKERS}>:MSPINEL_TEST_MARKERS=1>)

# picolibc's fflush(NULL) dereferences the NULL instead of flushing every
# stream; sp_esp.c's __wrap_fflush takes it (every VM's runtime calls it).
if(CONFIG_LIBC_PICOLIBC)
  target_link_libraries(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=fflush")
endif()

if(CMAKE_BUILD_EARLY_EXPANSION)
  return()
endif()

# lwIP started by the first socket (port/net.c): an archive of its own, for a program
# without any to leave out
add_library(mspinel_net STATIC port/net.c)
target_link_libraries(mspinel_net PRIVATE ${COMPONENT_LIB})
target_link_libraries(${COMPONENT_LIB} INTERFACE mspinel_net
  "-Wl,--wrap=lwip_socket" "-Wl,--wrap=lwip_connect" "-Wl,--wrap=lwip_getaddrinfo")

# What each VM links a copy of its own of (core/cmake/vms.cmake). The runtime
# is -Os, not Spinel's -O2: it is most of a program's flash.
add_library(mspinel_rt STATIC ${SPINEL_RT_SRCS})
target_link_libraries(mspinel_rt PRIVATE ${COMPONENT_LIB})
# port/ and lib/newlib ahead of every other component's headers, as for the component
target_include_directories(mspinel_rt BEFORE PRIVATE ${SPINEL_PORT_INCLUDES} ${SPINEL_LIB} ${SPINEL_RT_INCLUDES})
target_compile_options(mspinel_rt PRIVATE -Os -Wno-all -w)

add_library(mspinel_vm_support STATIC ${SPINEL_SUPPORT_SRCS})
target_link_libraries(mspinel_vm_support PRIVATE ${COMPONENT_LIB})
target_include_directories(mspinel_vm_support PRIVATE ${SPINEL_SUPPORT_INCLUDES})
set_source_files_properties(${SPINEL_SUPPORT_SRCS} PROPERTIES COMPILE_OPTIONS "-O2;-w")

add_library(mspinel_vm_entry INTERFACE)
target_sources(mspinel_vm_entry INTERFACE ${MSPINEL_VM_C})
target_link_libraries(mspinel_vm_entry INTERFACE ${COMPONENT_LIB})
