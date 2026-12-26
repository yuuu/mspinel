# Spinel on the Pico SDK: its runtime (libspinel_rt's members) compiled
# from the Spinel checkout at $SPINEL_DIR for the RP2350, and the Ruby VMs
# that run programs on it. Nothing in that checkout is changed: what
# picolibc and the SDK lack comes from Spinel's lib/newlib headers (a
# newlib or picolibc board's), and what is this port's own from port/ ahead
# of them.
#
# Its C, by how it is linked:
# - once for the whole firmware, the component itself: port/ and core's
#   vms.c (the table of VMs, mspinel_vm.h)
# - into each VM's object (core/cmake/vms.cmake): core's vm.c
#   (mspinel_vm_entry), Spinel's packages' C (mspinel_vm_support) and the
#   runtime (mspinel_rt)
include(${CMAKE_CURRENT_LIST_DIR}/../../../core/cmake/runtime.cmake)
set(HERE ${CMAKE_CURRENT_LIST_DIR})

# The SDK's libraries are INTERFACE ones, compiled into whatever links
# them. The firmware links them once (spinel, below); the archives and the
# VMs' objects take the headers alone, from here.
add_library(spinel_headers INTERFACE)
# port/ and lib/newlib are searched in this order before the toolchain's
# headers, each of which reads the next one's (#include_next)
target_include_directories(spinel_headers BEFORE INTERFACE
  ${HERE}/port ${SPINEL_LIB}/newlib ${MSPINEL_CORE_INCLUDE} ${HERE}/config ${SPINEL_LIB})
target_link_libraries(spinel_headers INTERFACE
  pico_base_headers pico_platform_headers pico_time_headers pico_rand_headers hardware_sync_headers
  pico_async_context_base_headers pico_lwip_headers pico_lwip_arch_headers pico_lwip_contrib_freertos_headers)
target_include_directories(spinel_headers INTERFACE
  $<TARGET_PROPERTY:FreeRTOS-Kernel,INTERFACE_INCLUDE_DIRECTORIES>
  $<TARGET_PROPERTY:FreeRTOS-Kernel-Core,INTERFACE_INCLUDE_DIRECTORIES>)
target_compile_definitions(spinel_headers INTERFACE
  $<TARGET_PROPERTY:FreeRTOS-Kernel,INTERFACE_COMPILE_DEFINITIONS>
  $<TARGET_PROPERTY:FreeRTOS-Kernel-Core,INTERFACE_COMPILE_DEFINITIONS>
  # picolibc declares the POSIX clocks for a system that says it has them
  # (port/sp_pico.c); Spinel's lib/newlib declares directories for one
  # that says it has none
  _POSIX_TIMERS=200809L _POSIX_MONOTONIC_CLOCK=200809L SP_NO_DIRENT=1
  MSPINEL_HOSTNAME="${MSPINEL_HOSTNAME}"
  $<$<BOOL:${MSPINEL_STACK_CHECK}>:MSPINEL_STACK_CHECK=1>
  $<$<BOOL:${MSPINEL_TEST_MARKERS}>:MSPINEL_TEST_MARKERS=1>)

list(APPEND SPINEL_DEFS -include sp_pico_config.h -ffunction-sections -fdata-sections)

# The runtime, an archive the firmware does not link: every Ruby VM takes
# the members it needs from it into an object of its own, so each VM has its
# own copy of Spinel's globals. -Os rather than Spinel's -O2: it is most of
# a program's flash. The generated C, the program's own code, keeps -O2.
add_library(mspinel_rt STATIC ${SPINEL_RT_SRCS})
target_link_libraries(mspinel_rt PRIVATE spinel_headers)
target_include_directories(mspinel_rt PRIVATE ${SPINEL_RT_INCLUDES})
target_compile_options(mspinel_rt PRIVATE ${SPINEL_DEFS} -Os -w)

# What each VM takes its own copy of besides the runtime, as the archive
# members it needs: C that calls the runtime (Spinel's bundled packages)
add_library(mspinel_vm_support STATIC ${SPINEL_SUPPORT_SRCS})
target_link_libraries(mspinel_vm_support PRIVATE spinel_headers)
target_include_directories(mspinel_vm_support PRIVATE ${SPINEL_SUPPORT_INCLUDES})
target_compile_options(mspinel_vm_support PRIVATE ${SPINEL_DEFS} -O2 -w)

# The VM's own side, compiled into every VM's object whole, as it defines
# malloc, exit and atexit for the VM, which no archive lookup would pull
# in: mspinel_add_vm links this, and each VM compiles the source with its
# own MSPINEL_VM_RUN. Never in the component's sources: there it would
# take malloc and exit over for the whole firmware.
add_library(mspinel_vm_entry INTERFACE)
target_sources(mspinel_vm_entry INTERFACE ${MSPINEL_VM_C})
target_link_libraries(mspinel_vm_entry INTERFACE spinel_headers)
target_compile_options(mspinel_vm_entry INTERFACE ${SPINEL_DEFS})

# The component itself: what stands in for the C library (one for the whole
# firmware, shared by every VM), the table of VMs, and the parts of the SDK
# they use
add_library(spinel INTERFACE)
target_sources(spinel INTERFACE
  ${HERE}/port/sp_pico.c ${HERE}/port/sockets.c ${HERE}/port/console.c ${HERE}/port/heap.c ${HERE}/port/err.c ${HERE}/port/locks.c ${HERE}/port/radio.c
  ${HERE}/port/os.c ${MSPINEL_CORE_SRCS})
target_link_libraries(spinel INTERFACE
  spinel_headers pico_stdlib pico_rand pico_thread_local FreeRTOS-Kernel
  pico_async_context_freertos pico_lwip_core pico_lwip_core4 pico_lwip_api pico_lwip_netif pico_lwip_freertos)
target_compile_definitions(spinel INTERFACE
  # the SDK sets these in a <picotls.h> of its own, which picolibc.specs puts
  # picolibc's ahead of
  PICO_THREAD_LOCAL_SUPPORT_THREAD_POINTER=1 PICO_THREAD_LOCAL_SUPPORT_EMUTLS=0
  # malloc and free are port/heap.c's, with a lock of its own
  PICO_USE_MALLOC_MUTEX=0 PICO_MALLOC_PANIC=0
  # putchar and the rest go through picolibc's stdout, and so console.c
  PICO_STDIO_SHORT_CIRCUIT_CLIB_FUNCS=0)
target_link_options(spinel INTERFACE
  # console.c in place of the SDK's character at a time
  -Wl,--wrap=stdio_putchar -Wl,--wrap=stdio_getchar -Wl,--wrap=stdio_flush
  # a task that changes cores while it reads its thread pointer (sp_pico.c)
  -Wl,--wrap=__aeabi_read_tp
  # picolibc's fflush(NULL) dereferences the NULL (sp_pico.c)
  -Wl,--wrap=fflush)
