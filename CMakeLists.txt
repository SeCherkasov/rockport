cmake_minimum_required(VERSION 3.20)
project(nfsmw_decomp CXX)

# Both supported binaries use GCC's runtime and GNU assembler conventions.
# Do not silently configure a second compiler ABI for the game records/thunks.
if(NOT CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    message(FATAL_ERROR "Rockport requires GCC (MinGW-w64 GCC on Windows)")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/profiles/xbox360"
    DESTINATION assets/profiles COMPONENT Xbox360Profile)

# These shipping game modules also build with the native x64 ABI.
set(nfs_native_file_sources
    src/game/file/checksums.cpp
    src/game/file/archives/jdlz_decoder.cpp
    src/game/file/archives/packed_block.cpp
)
option(NFS_BUILD_X64 "Build the native x86-64 executable and game modules" OFF)
if(NFS_BUILD_X64)
    if(NOT CMAKE_SIZEOF_VOID_P EQUAL 8 OR
       NOT CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$" OR
       NOT (MINGW OR CMAKE_SYSTEM_NAME STREQUAL "Linux"))
        message(FATAL_ERROR "The x86-64 modules require Linux or Windows with MinGW-w64")
    endif()
    include(cmake/math_x64.cmake)
    include(cmake/gameplay_x64.cmake)
    include(cmake/presentation_x64.cmake)
    include(cmake/frontend_x64.cmake)
    include(cmake/movie_codecs.cmake)
    nfs_add_movie_codecs()
    add_library(rockport_x64_objects OBJECT
        src/core/hook.cpp
        ${nfs_native_file_sources}
        ${nfs_native_math_sources}
        ${nfs_native_gameplay_sources}
        ${nfs_native_presentation_sources}
        ${nfs_native_frontend_sources}
        src/game/file/archives/archive_directory.cpp
        src/game/runtime/record_search.cpp
        src/game/sim/quick_game_time_interpolation.cpp
        src/game/math/scalar/scalar_selection.cpp
        src/game/runtime/floating_point_environment.cpp
        src/platform/fp_environment.cpp
        src/game/save/storage_file_format.cpp
        src/game/net/transport/bitstream_record_read.cpp
        src/game/net/transport/bitstream_record_write.cpp
        src/game/net/transport/bitstream_record_reset.cpp
    )
    set_target_properties(rockport_x64_objects PROPERTIES POSITION_INDEPENDENT_CODE ON)
    target_include_directories(rockport_x64_objects PRIVATE src)
    target_link_libraries(rockport_x64_objects PRIVATE nfs_movie_codecs)
    set_source_files_properties(${nfs_native_math_sources} ${nfs_native_gameplay_sources} ${nfs_native_presentation_sources} ${nfs_native_frontend_sources} src/game/sim/quick_game_time_interpolation.cpp
        PROPERTIES COMPILE_OPTIONS "-frounding-math;-ffp-contract=off")
    # These entries interleave float accesses and raw four-byte component copies.
    set_property(SOURCE src/game/math/geometry/legacy_geometry.cpp
        src/game/ai/steering/capsule_avoidance_segment_offset.cpp
        src/game/ai/steering/capsule_avoidance_geometry.cpp
        src/game/ai/steering/capsule_avoidance_prediction.cpp
        src/game/ai/control/performance_limiter.cpp APPEND
        PROPERTY COMPILE_OPTIONS -fno-strict-aliasing)
    target_compile_options(rockport_x64_objects PRIVATE -Wall -Wextra -Werror=return-type)
    add_library(rockport_x64 STATIC $<TARGET_OBJECTS:rockport_x64_objects>)
    add_library(rockport_modules SHARED $<TARGET_OBJECTS:rockport_x64_objects>)
    target_link_libraries(rockport_x64 PUBLIC nfs_movie_codecs)
    target_link_libraries(rockport_modules PRIVATE nfs_movie_codecs)
    if(NOT WIN32)
        set_target_properties(rockport_modules PROPERTIES INSTALL_RPATH "$ORIGIN")
    endif()
    target_link_options(rockport_modules PRIVATE -Wl,--no-undefined)
    set_target_properties(rockport_modules PROPERTIES PREFIX "" OUTPUT_NAME "rockport-modules-x64")
    include(cmake/render_backend_x64.cmake)
    include(cmake/native_executable_x64.cmake)
    install(TARGETS rockport_modules LIBRARY DESTINATION lib RUNTIME DESTINATION lib)
    if(MINGW)
        # Import the Windows binary32/binary64 functions directly. MinGW's
        # default substitutes for these math functions contain x87.
        set(nfs_math_import "${CMAKE_CURRENT_BINARY_DIR}/librockport_ucrt_math.a")
        add_custom_command(OUTPUT "${nfs_math_import}"
            COMMAND "${CMAKE_DLLTOOL}" -d "${CMAKE_CURRENT_SOURCE_DIR}/cmake/windows_x64_math.def"
                    -l "${nfs_math_import}"
            DEPENDS cmake/windows_x64_math.def VERBATIM)
        add_custom_target(nfs_math_import DEPENDS "${nfs_math_import}")
        add_dependencies(rockport_modules nfs_math_import)
        add_dependencies(rockport_x64 nfs_math_import)
        add_dependencies(rockport_game nfs_math_import)
        target_sources(rockport_x64_objects PRIVATE
            src/platform/windows_x64_sincos.cpp
            src/platform/windows_x64_format.cpp)
        set_source_files_properties(src/platform/windows_x64_sincos.cpp PROPERTIES COMPILE_OPTIONS "-fno-builtin")
        target_link_libraries(rockport_modules PRIVATE "${nfs_math_import}")
        target_link_libraries(rockport_x64 INTERFACE "${nfs_math_import}")
        # Resolve imports against the target toolchain when packaging on Linux.
        set(nfs_runtime_dirs)
        foreach(dir IN LISTS CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES)
            list(APPEND nfs_runtime_dirs "${dir}" "${dir}/../bin")
        endforeach()
        configure_file(cmake/install_mingw_runtime.cmake.in
            "${CMAKE_CURRENT_BINARY_DIR}/install_mingw_runtime.cmake" @ONLY)
        install(SCRIPT "${CMAKE_CURRENT_BINARY_DIR}/install_mingw_runtime.cmake")
    endif()
    return()
endif()

# Game records and register thunks retain the original 32-bit layout on both
# hosts. Configure Linux separately with cmake/linux-i686.cmake.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4 OR (NOT WIN32 AND NOT CMAKE_SYSTEM_NAME STREQUAL "Linux"))
    message(FATAL_ERROR
        "Use a 32-bit Windows or Linux toolchain:\n"
        "  cmake -B build/exe -DCMAKE_TOOLCHAIN_FILE=cmake/i686-mingw.cmake\n"
        "  cmake -B build/linux -DCMAKE_TOOLCHAIN_FILE=cmake/linux-i686.cmake")
endif()

# Link the subject modules into the native Rockport executable on either platform.
add_library(nfsmw_decomp STATIC
    src/core/hash.cpp
    src/core/config.cpp
    src/core/hook.cpp
)
if(WIN32)
    target_sources(nfsmw_decomp PRIVATE src/core/log.cpp src/core/paths.cpp)
else()
    target_sources(nfsmw_decomp PRIVATE
        src/platform/linux/log.cpp src/platform/linux/paths.cpp)
endif()

# Explicit subject modules; each translation unit is listed in its owning module.
include(cmake/modules/ai.cmake)
include(cmake/modules/anim.cmake)
include(cmake/modules/array.cmake)
include(cmake/modules/attrib.cmake)
include(cmake/modules/audio.cmake)
include(cmake/modules/camera.cmake)
include(cmake/modules/car.cmake)
include(cmake/modules/containers.cmake)
include(cmake/modules/dead.cmake)
include(cmake/modules/egami.cmake)
include(cmake/modules/expr.cmake)
include(cmake/modules/file.cmake)
include(cmake/modules/frontend.cmake)
include(cmake/modules/hash.cmake)
include(cmake/modules/init.cmake)
include(cmake/modules/input.cmake)
include(cmake/modules/lua.cmake)
include(cmake/modules/math.cmake)
set_property(SOURCE src/game/math/geometry/legacy_geometry.cpp
        src/game/ai/steering/capsule_avoidance_segment_offset.cpp
        src/game/ai/steering/capsule_avoidance_geometry.cpp
        src/game/ai/steering/capsule_avoidance_prediction.cpp
        src/game/ai/control/performance_limiter.cpp APPEND
    PROPERTY COMPILE_OPTIONS -fno-strict-aliasing)
include(cmake/modules/memory.cmake)
include(cmake/modules/message.cmake)
include(cmake/modules/net.cmake)
include(cmake/modules/nis.cmake)
include(cmake/vulkan_headers.cmake)
include(cmake/modules/platform.cmake)
include(cmake/render_assets.cmake)
include(cmake/vulkan_recipe_seeds.cmake)
include(cmake/profile_resources.cmake)
include(cmake/modules/protect.cmake)
include(cmake/modules/race.cmake)
include(cmake/modules/render.cmake)
include(cmake/modules/runtime.cmake)
include(cmake/modules/script.cmake)
include(cmake/modules/sim.cmake)
include(cmake/modules/stl.cmake)
include(cmake/modules/string.cmake)
include(cmake/modules/text.cmake)
include(cmake/modules/thread.cmake)
include(cmake/modules/time.cmake)
include(cmake/modules/video.cmake)
include(cmake/modules/world.cmake)
include(cmake/modules/original_data.cmake)
set_source_files_properties(${nfs_data_sources} PROPERTIES COMPILE_OPTIONS -fno-ident)

target_include_directories(nfsmw_decomp PRIVATE src)

target_compile_options(nfsmw_decomp PRIVATE
    -Wall -Wextra
    # A non-void body that falls off its end is cut short by -O3 and runs
    # into whatever GCC placed next (OrderThreePairs, 0x00455670).
    -Werror=return-type
    -fno-exceptions       # MSVC unwind boundaries are restored explicitly.
    -fno-rtti

    # The original dereferences null on paths it never takes, and it does so
    # deliberately often enough that this is not an accident to be fixed. The
    # collection loader increments through a null parent at 0x004580C3; the
    # class table lookup that feeds it is unguarded; the reserve loop writes
    # through a failed allocation. Without this flag GCC reads those as proof
    # that the pointer cannot be null, hoists the tests, and replaces the
    # faulting path with ud2 — so our version stops doing what the original
    # does on exactly the paths we claim to reproduce.
    -fno-delete-null-pointer-checks
)

# The string library transcribes loops that GCC recognises and replaces with
# calls into libc — nfs::str::Length became a call to strlen that way. The
# result was correct, but it is not what we are building, and it is not what
# the original does. The flag is scoped to this one file on purpose: applied to
# the whole target it also disarms the deliberate __builtin_memset in
# FastMemAlloc, which is there to stand in for an inlined fill.
# The same applies to the hash family: HashString spells out the strlen the
# original spells out, and GCC was calling libc for it in the hottest function
# the module has.
# frontend/textleaves.cpp по той же причине: в нём лежат транскрипции memset, strcpy и
# strlen самой игры (0x005b0e80 и соседние), и без флага GCC узнаёт их и
# заменяет вызовом в libc, которой рядом с игрой нет.
set_source_files_properties(src/game/string/string.cpp src/core/hash.cpp
    src/game/frontend/text/textleaves.cpp
    src/game/attrib/legacy/releasearray.cpp
    src/game/audio/legacy/findvalue.cpp
    src/game/audio/mixer/interleavebits.cpp
    src/game/car/legacy/storequad.cpp
    src/game/frontend/legacy/eastereggscleargroup.cpp
    src/game/frontend/legacy/frontendleaves.cpp
    src/game/init/bindings/indexofkey.cpp
    src/game/math/curves/lerp2.cpp
    src/game/message/events/eventhandlerat.cpp
    src/game/stl/legacy/insertafter.cpp
    src/game/stl/algorithms/lowerboundfloat.cpp
    src/game/text/handletextkey.cpp
    src/game/world/roads/unloaderquickspline.cpp
    PROPERTIES COMPILE_OPTIONS -fno-builtin)

if(WIN32)
    include(cmake/win32_executable.cmake)
else()
    include(cmake/linux_executable.cmake)
endif()
