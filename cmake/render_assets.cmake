find_program(NFSMW_GLSLANG_EXECUTABLE NAMES glslangValidator REQUIRED)
find_program(NFSMW_HOST_CXX NAMES c++ g++ clang++ NO_CMAKE_FIND_ROOT_PATH REQUIRED)
set(nfs_material_sources "${CMAKE_SOURCE_DIR}/src/game/render/effects/assets")
set(nfs_material_packer "${CMAKE_BINARY_DIR}/host_tools/build_material_assets${CMAKE_HOST_EXECUTABLE_SUFFIX}")
add_custom_command(OUTPUT "${nfs_material_packer}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/host_tools"
    COMMAND "${NFSMW_HOST_CXX}" -std=c++17 -O2
        "${CMAKE_SOURCE_DIR}/tools/render/build_material_assets.cpp" -o "${nfs_material_packer}"
    DEPENDS "${CMAKE_SOURCE_DIR}/tools/render/build_material_assets.cpp"
    VERBATIM)
file(GLOB nfs_material_glsl CONFIGURE_DEPENDS "${nfs_material_sources}/shaders/*.vert" "${nfs_material_sources}/shaders/*.frag")
set(nfs_native_material_code "${CMAKE_BINARY_DIR}/material_shader_code.inc")
add_custom_command(OUTPUT "${nfs_native_material_code}"
    COMMAND "${nfs_material_packer}" "${nfs_material_sources}"
        "${nfs_material_sources}/shaders.list" "${nfs_native_material_code}" "${NFSMW_GLSLANG_EXECUTABLE}"
    DEPENDS "${nfs_material_packer}" ${nfs_material_glsl}
        "${nfs_material_sources}/shaders.list" "${NFSMW_GLSLANG_EXECUTABLE}"
    VERBATIM)
set_source_files_properties("${nfs_material_sources}/materials.cpp" PROPERTIES
    OBJECT_DEPENDS "${nfs_native_material_code}")
target_sources(nfsmw_decomp PRIVATE "${nfs_material_sources}/materials.cpp" "${nfs_native_material_code}")
target_include_directories(nfsmw_decomp PRIVATE "${CMAKE_BINARY_DIR}")
