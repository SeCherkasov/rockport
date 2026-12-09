# Native device/material owners for the x86-64 computational modules.
# Both GPU implementations already support Windows and SDL/POSIX hosts.
include("${CMAKE_CURRENT_LIST_DIR}/vulkan_headers.cmake")

set(nfs_x64_render_backend_sources
    src/platform/game_directory.cpp
    src/platform/native_frontend_window.cpp
    src/platform/render/native.cpp
    src/platform/render/threaded_device.cpp
    src/platform/win32/render_backend.cpp
    src/platform/win32/render_commands.cpp
    src/platform/win32/render_opengl.cpp
    src/platform/win32/render_vulkan.cpp
    src/platform/fixed_task_pool.cpp
    src/platform/perf_overlay.cpp
    src/platform/perf_capture.cpp
    src/platform/display_mode.cpp
    src/platform/framepacing.cpp
    src/platform/performance_clock_x64.cpp
    src/platform/monitor_refresh_x64.cpp
    src/game/render/scene/render_frame_stamp_native.cpp
    src/game/ai/pursuit/pursuit_perf.cpp
    src/core/config.cpp
)
set(nfs_x64_render_libraries Vulkan::Headers)
if(WIN32)
    list(APPEND nfs_x64_render_backend_sources src/core/log.cpp src/core/paths.cpp)
    list(APPEND nfs_x64_render_libraries user32 gdi32 opengl32 winmm psapi advapi32)
else()
    list(APPEND nfs_x64_render_backend_sources
        src/platform/linux/log.cpp src/platform/linux/paths.cpp
        src/platform/linux/monitor_refresh.cpp)
    find_path(NFSMW_X64_SDL2_INCLUDE_DIR SDL2/SDL.h REQUIRED)
    find_library(NFSMW_X64_SDL2_LIBRARY NAMES SDL2-2.0 SDL2 libSDL2-2.0.so.0 REQUIRED)
    target_include_directories(rockport_x64_objects SYSTEM PRIVATE "${NFSMW_X64_SDL2_INCLUDE_DIR}")
    find_path(NFSMW_X64_XRANDR_INCLUDE_DIR X11/extensions/Xrandr.h)
    if(NFSMW_X64_XRANDR_INCLUDE_DIR)
        if(NOT NFSMW_X64_XRANDR_INCLUDE_DIR IN_LIST CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
            set_property(SOURCE src/platform/linux/monitor_refresh.cpp APPEND PROPERTY
                INCLUDE_DIRECTORIES "${NFSMW_X64_XRANDR_INCLUDE_DIR}")
        endif()
        set_property(SOURCE src/platform/linux/monitor_refresh.cpp APPEND PROPERTY
            COMPILE_DEFINITIONS NFSMW_HAVE_XRANDR_HEADERS=1)
    endif()
    list(APPEND nfs_x64_render_libraries "${NFSMW_X64_SDL2_LIBRARY}" dl pthread)
endif()

# The shader bodies are code; authored resource records remain external files.
find_program(NFSMW_GLSLANG_EXECUTABLE NAMES glslangValidator REQUIRED)
find_program(NFSMW_HOST_CXX NAMES c++ g++ clang++ NO_CMAKE_FIND_ROOT_PATH REQUIRED)
set(nfs_x64_material_sources "${CMAKE_SOURCE_DIR}/src/game/render/effects/assets")
set(nfs_x64_material_packer "${CMAKE_BINARY_DIR}/host_tools/build_material_assets${CMAKE_HOST_EXECUTABLE_SUFFIX}")
add_custom_command(OUTPUT "${nfs_x64_material_packer}"
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_BINARY_DIR}/host_tools"
    COMMAND "${NFSMW_HOST_CXX}" -std=c++17 -O2
        "${CMAKE_SOURCE_DIR}/tools/render/build_material_assets.cpp" -o "${nfs_x64_material_packer}"
    DEPENDS "${CMAKE_SOURCE_DIR}/tools/render/build_material_assets.cpp"
    VERBATIM)
file(GLOB nfs_x64_material_glsl CONFIGURE_DEPENDS
    "${nfs_x64_material_sources}/shaders/*.vert" "${nfs_x64_material_sources}/shaders/*.frag")
set(nfs_x64_material_code "${CMAKE_BINARY_DIR}/material_shader_code.inc")
add_custom_command(OUTPUT "${nfs_x64_material_code}"
    COMMAND "${nfs_x64_material_packer}" "${nfs_x64_material_sources}"
        "${nfs_x64_material_sources}/shaders.list" "${nfs_x64_material_code}" "${NFSMW_GLSLANG_EXECUTABLE}"
    DEPENDS "${nfs_x64_material_packer}" ${nfs_x64_material_glsl}
        "${nfs_x64_material_sources}/shaders.list" "${NFSMW_GLSLANG_EXECUTABLE}"
    VERBATIM)
set_source_files_properties("${nfs_x64_material_sources}/materials.cpp" PROPERTIES
    OBJECT_DEPENDS "${nfs_x64_material_code}")
target_sources(rockport_x64_objects PRIVATE ${nfs_x64_render_backend_sources}
    "${nfs_x64_material_sources}/materials.cpp" "${nfs_x64_material_code}")
target_include_directories(rockport_x64_objects PRIVATE "${CMAKE_BINARY_DIR}")
target_link_libraries(rockport_x64_objects PRIVATE Vulkan::Headers)
target_link_libraries(rockport_x64 PUBLIC ${nfs_x64_render_libraries})
target_link_libraries(rockport_modules PRIVATE ${nfs_x64_render_libraries})
