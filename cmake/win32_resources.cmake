# Windows resources contain the platform directory and application icon only.
# Build a single resource object with the byte layout declared by the fragments.
set(nfs_rsrc_fragments
    "${CMAKE_SOURCE_DIR}/src/platform/win32/resources/directory.S"
    "${CMAKE_SOURCE_DIR}/src/platform/win32/resources/icon_1.S"
    "${CMAKE_SOURCE_DIR}/src/platform/win32/resources/idi_icon1.S")
file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/data")
set(nfs_rsrc_assembler "${CMAKE_SOURCE_DIR}/src/platform/win32/resources/assemble.cmake")
set(nfs_rsrc_assembly "${CMAKE_BINARY_DIR}/data/windows_resources.S")
set(nfs_rsrc_object "${CMAKE_BINARY_DIR}/data/windows_resources.o")
add_custom_command(
    OUTPUT "${nfs_rsrc_object}"
    BYPRODUCTS "${nfs_rsrc_assembly}"
    COMMAND "${CMAKE_COMMAND}" -P "${nfs_rsrc_assembler}"
            "${nfs_rsrc_assembly}" ${nfs_rsrc_fragments}
    COMMAND i686-w64-mingw32-as -o "${nfs_rsrc_object}" "${nfs_rsrc_assembly}"
    DEPENDS "${nfs_rsrc_assembler}" ${nfs_rsrc_fragments}
    VERBATIM)
set(nfs_data_objects "${nfs_rsrc_object}")
