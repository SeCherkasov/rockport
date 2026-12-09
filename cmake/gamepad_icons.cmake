# Build the packer for the build host, including when cross-compiling the game.
find_program(NFSMW_HOST_CXX NAMES c++ g++ clang++ NO_CMAKE_FIND_ROOT_PATH REQUIRED)
set(nfs_gamepad_host_suffix "")
if(CMAKE_HOST_WIN32)
    set(nfs_gamepad_host_suffix ".exe")
endif()
set(nfs_gamepad_packer "${CMAKE_BINARY_DIR}/host_tools/build_gamepad_icons${nfs_gamepad_host_suffix}")
add_custom_command(OUTPUT "${nfs_gamepad_packer}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/host_tools"
    COMMAND "${NFSMW_HOST_CXX}" -std=c++17 -O2
        "${CMAKE_SOURCE_DIR}/tools/render/build_gamepad_icons.cpp" -o "${nfs_gamepad_packer}"
    DEPENDS "${CMAKE_SOURCE_DIR}/tools/render/build_gamepad_icons.cpp"
        "${CMAKE_SOURCE_DIR}/tools/render/texture_pack_builder.h"
    VERBATIM)
file(GLOB_RECURSE nfs_gamepad_dds CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/assets/gamepad/*.dds")
# Record the file list so removing an image also invalidates the generated pack.
file(GENERATE OUTPUT "${CMAKE_BINARY_DIR}/port_assets/gamepad_inputs.txt" CONTENT "${nfs_gamepad_dds}\n")
set(nfs_gamepad_tpk "${CMAKE_BINARY_DIR}/port_assets/ROCKPORT_GAMEPAD.TPK")
add_custom_command(OUTPUT "${nfs_gamepad_tpk}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/port_assets"
    COMMAND "${nfs_gamepad_packer}" "${CMAKE_SOURCE_DIR}/assets/gamepad" "${nfs_gamepad_tpk}"
    DEPENDS "${nfs_gamepad_packer}" ${nfs_gamepad_dds}
        "${CMAKE_BINARY_DIR}/port_assets/gamepad_inputs.txt"
    VERBATIM)
add_custom_target(rockport_gamepad_icons ALL DEPENDS "${nfs_gamepad_tpk}")
if(NFS_BUILD_X64)
    add_dependencies(rockport rockport_gamepad_icons)
else()
    add_dependencies(nfsmw_decomp rockport_gamepad_icons)
endif()
install(FILES "${nfs_gamepad_tpk}" DESTINATION assets COMPONENT GamepadIcons)
