# Native Linux executable, using the same game code and typed data definitions.
# ELF relocations resolve copied pointers directly; no PE loader or Wine is used.
find_package(Python3 3.10 REQUIRED COMPONENTS Interpreter)
target_compile_definitions(nfsmw_decomp PRIVATE NFS_NATIVE_LINUX)

add_executable(rockport
    src/app/main.cpp
    src/game/runtime/lifecycle.cpp
    src/platform/linux/process_startup.cpp
    src/platform/game_directory.cpp
    ${nfs_data_sources})
set_target_properties(rockport PROPERTIES OUTPUT_NAME rockport)
target_include_directories(rockport PRIVATE src)
target_compile_definitions(rockport PRIVATE NFS_NATIVE_LINUX)
target_compile_options(rockport PRIVATE
    -Wall -Wextra -Werror=return-type -fno-exceptions -fno-rtti)
target_link_libraries(rockport PRIVATE
    "$<LINK_LIBRARY:WHOLE_ARCHIVE,nfsmw_decomp>" ${CMAKE_DL_LIBS} pthread m)

# Bind code labels to our implementations and check local data offsets.
set(nfs_linux_names "${CMAKE_BINARY_DIR}/linux_names.ld")
add_custom_command(OUTPUT "${nfs_linux_names}"
    COMMAND "${CMAKE_COMMAND}" -E env "PYTHONPATH=${CMAKE_SOURCE_DIR}/tools"
        "${Python3_EXECUTABLE}" -m nfsre.linuxnames
        "$<TARGET_FILE:nfsmw_decomp>"
        "${CMAKE_SOURCE_DIR}/src" "${nfs_linux_names}"
        "${CMAKE_NM}"
    DEPENDS nfsmw_decomp tools/nfsre/linuxnames.py tools/nfsre/datanames.py
        tools/nfsre/dataruns.py
        src/core/original_data/removed.txt ${nfs_data_sources}
    VERBATIM)
add_custom_target(nfs_linux_names DEPENDS "${nfs_linux_names}")
add_dependencies(rockport nfs_linux_names)
target_link_options(rockport PRIVATE
    "-Wl,-T,${CMAKE_SOURCE_DIR}/cmake/linux_data_layout.ld"
    "-Wl,${nfs_linux_names}"
    "-Wl,-Map,${CMAKE_BINARY_DIR}/nfsmw_decomp.map"
    -Wl,-z,noexecstack)
set_property(TARGET rockport APPEND PROPERTY LINK_DEPENDS
    "${nfs_linux_names}" "${CMAKE_SOURCE_DIR}/cmake/linux_data_layout.ld")
