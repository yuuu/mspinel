# The sources of Spinel's runtime and what both halves of a program are
# compiled with, for the port's build of mspinel_rt, mspinel_vm_support and
# mspinel_vm_entry (vms.cmake).
#
# Out: SPINEL_LIB, SPINEL_RT_SRCS, SPINEL_RT_INCLUDES, SPINEL_SUPPORT_SRCS,
#      SPINEL_SUPPORT_INCLUDES, SPINEL_DEFS, and MSPINEL_CORE_SRCS and
#      MSPINEL_CORE_INCLUDE, core's own C linked once for the firmware
set(SPINEL_DIR $ENV{SPINEL_DIR})
if(NOT SPINEL_DIR)
  message(FATAL_ERROR "SPINEL_DIR is not set (the Docker image sets it)")
endif()
set(SPINEL_LIB ${SPINEL_DIR}/lib)

# RT_MEMBERS and RE_SRC of Spinel's Makefile
set(SPINEL_RT_MEMBERS
  sp_bigint sp_crypto sp_pack sp_time sp_core sp_net sp_system sp_gc sp_slab
  sp_alloc sp_dtoa sp_marshal sp_format sp_format_nf sp_string sp_inspect
  sp_poly_cold sp_open_eq sp_array sp_str sp_str_cold sp_str_crypt sp_hash
  sp_proc sp_exc sp_re sp_random sp_fiber sp_sched sp_io sp_iobuffer sp_cold sp_enum_str
  sp_process sp_process_status sp_rtclass sp_dsend sp_core_methods)
set(SPINEL_RE_SRCS re_compile re_exec re_utf8 unicase re_spinel)
set(SPINEL_RT_SRCS)
foreach(m ${SPINEL_RT_MEMBERS})
  list(APPEND SPINEL_RT_SRCS ${SPINEL_LIB}/${m}.c)
endforeach()
foreach(m ${SPINEL_RE_SRCS})
  list(APPEND SPINEL_RT_SRCS ${SPINEL_LIB}/regexp/${m}.c)
endforeach()
set(SPINEL_RT_INCLUDES ${SPINEL_LIB}/regexp ${SPINEL_LIB}/regexp/shim)

# C that calls the runtime (Spinel's bundled packages)
set(SPINEL_PACKAGES ${SPINEL_DIR}/packages)
set(SPINEL_SUPPORT_SRCS
  ${SPINEL_PACKAGES}/json/sp_json.c
  ${SPINEL_PACKAGES}/stringio/sp_stringio.c
  ${SPINEL_PACKAGES}/strscan/sp_strscan.c
  ${SPINEL_PACKAGES}/base64/sp_base64.c)
set(SPINEL_SUPPORT_INCLUDES ${SPINEL_PACKAGES}/json ${SPINEL_PACKAGES}/stringio)

# What Spinel's Makefile gives the runtime (COPT) and the generated
# program, for both halves of the program to agree. The port adds
# -include of its table sizes.
set(SPINEL_DEFS -DSP_ONE_STRING -ffp-contract=off)

get_filename_component(core ${CMAKE_CURRENT_LIST_DIR}/.. ABSOLUTE)
set(MSPINEL_VM_C ${core}/vm/vm.c)
set(MSPINEL_CORE_SRCS ${core}/vm/vms.c ${core}/vm/err.c)
set(MSPINEL_CORE_INCLUDE ${core}/include)
