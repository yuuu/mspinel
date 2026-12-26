# The Ruby programs of a firmware and the C they come with, for a port's
# CMakeLists.txt to include before it makes its target.
#
# In:  MSPINEL_PORT, the port's name (ports/<name>/)
#      MSPINEL_BOARD, the board's (boards/<name>/), whose board.rb is
#      `require "board"`
#      MSPINEL_MAIN, the entry point, absolute or relative to the repository
#      MSPINEL_DEPS, the directory the project's path dependencies are in,
#      each at <name>/, or empty (rake build mounts them there)
# Out: MSPINEL_FIRMWARE_SRCS and MSPINEL_FIRMWARE_INCLUDES, what the port
#      adds to its target (MSPINEL_PACKAGE_C_SRCS are the hand-written ones)
#      then, once the target is there, it includes vms.cmake.
get_filename_component(MSPINEL_ROOT ${CMAKE_CURRENT_LIST_DIR}/../.. ABSOLUTE)
get_filename_component(RUBY_MAIN ${MSPINEL_MAIN} ABSOLUTE BASE_DIR ${MSPINEL_ROOT})
get_filename_component(RUBY_LIB ${RUBY_MAIN} DIRECTORY)
set(RUBY_PACKAGES ${MSPINEL_ROOT}/packages)
set(BOARD_DIR ${MSPINEL_ROOT}/boards/${MSPINEL_BOARD})
if(NOT EXISTS ${BOARD_DIR}/board.rb)
  message(FATAL_ERROR "MSPINEL_BOARD=${MSPINEL_BOARD}: no such board (boards/README.md)")
endif()
set(SPINEL_INCLUDES -I ${RUBY_PACKAGES} -I ${BOARD_DIR})
set(PACKAGE_ROOTS ${RUBY_PACKAGES})
if(MSPINEL_DEPS)
  file(GLOB dep_dirs LIST_DIRECTORIES true ${MSPINEL_DEPS}/*)
  foreach(dep ${dep_dirs})
    get_filename_component(dep_name ${dep} NAME)
    if(EXISTS ${RUBY_PACKAGES}/${dep_name} OR dep_name STREQUAL "board")
      message(FATAL_ERROR "the dependency ${dep_name} has the name of a bundled package; name it otherwise in spin.toml")
    endif()
  endforeach()
  list(APPEND SPINEL_INCLUDES -I ${MSPINEL_DEPS})
  list(APPEND PACKAGE_ROOTS ${MSPINEL_DEPS})
endif()

# The programs: "main", then every tasks/<name>.rb beside it, by name. Each
# becomes a VM: its generated C plus its own copy of Spinel's runtime,
# linked into one object (vms.cmake).
set(VM_NAMES main)
set(VM_main_SRC ${RUBY_MAIN})
file(GLOB TASK_PROGRAMS CONFIGURE_DEPENDS ${RUBY_LIB}/tasks/*.rb)
list(SORT TASK_PROGRAMS)
foreach(src ${TASK_PROGRAMS})
  get_filename_component(name ${src} NAME_WE)
  if(NOT name MATCHES "^[a-z_][a-z0-9_]*$" OR name STREQUAL "main")
    message(FATAL_ERROR "${src}: a task's file name must be a lowercase identifier other than main")
  endif()
  list(APPEND VM_NAMES ${name})
  set(VM_${name}_SRC ${src})
endforeach()

# The table of VMs that core/vm/vms.c starts them from
set(vm_decls "")
set(vm_rows "")
set(VM_OBJS)
foreach(vm ${VM_NAMES})
  string(APPEND vm_decls "int mspinel_vm_${vm}_run(mspinel_vm *, const char *, unsigned);\n")
  string(APPEND vm_rows "  { \"${vm}\", mspinel_vm_${vm}_run },\n")
  list(APPEND VM_OBJS ${CMAKE_CURRENT_BINARY_DIR}/vm_${vm}.o)
endforeach()
list(LENGTH VM_NAMES vm_count)
set(VM_TABLE_C ${CMAKE_CURRENT_BINARY_DIR}/vm_table.c)
file(CONFIGURE OUTPUT ${VM_TABLE_C} CONTENT "#include \"mspinel_vm.h\"
${vm_decls}const mspinel_vm_def mspinel_vm_defs[] = {
${vm_rows}};
const int mspinel_vm_def_count = ${vm_count};
")
set_source_files_properties(${VM_OBJS} PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)

# A package's C, linked once and shared by every VM (mspinel_vm.h): what is
# the same everywhere beside its .rb, and this port's in ports/<port>/. Its
# contract, which every port's C includes, is in include/. A package is one
# directory down, or two (net/mqtt). One this port has no C for is left out
# whole: check_ports.cmake names it when a program uses it.
set(MSPINEL_PACKAGE_C_SRCS)
set(MSPINEL_FIRMWARE_INCLUDES)
foreach(root ${PACKAGE_ROOTS})
  file(GLOB packages LIST_DIRECTORIES true CONFIGURE_DEPENDS ${root}/* ${root}/*/*)
  foreach(package ${packages})
    if(IS_DIRECTORY ${package}/ports AND NOT IS_DIRECTORY ${package}/ports/${MSPINEL_PORT})
      continue()
    endif()
    file(GLOB srcs CONFIGURE_DEPENDS ${package}/*.c ${package}/ports/${MSPINEL_PORT}/*.c)
    file(GLOB incs LIST_DIRECTORIES true CONFIGURE_DEPENDS ${package}/include)
    list(APPEND MSPINEL_PACKAGE_C_SRCS ${srcs})
    list(APPEND MSPINEL_FIRMWARE_INCLUDES ${incs})
  endforeach()
endforeach()
list(REMOVE_DUPLICATES MSPINEL_PACKAGE_C_SRCS)

set(MSPINEL_FIRMWARE_SRCS ${VM_TABLE_C} ${VM_OBJS} ${MSPINEL_PACKAGE_C_SRCS})
