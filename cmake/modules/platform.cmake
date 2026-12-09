# Windows compatibility services and diagnostics.
target_sources(nfsmw_decomp PRIVATE
    src/platform/runtime.cpp
    src/platform/legacy_callback_entries.cpp
    src/platform/debug_break.cpp
    src/platform/runtime_cleanup.cpp
    src/platform/native_unwind.cpp
    src/platform/native_seh_unwind.cpp
    src/platform/native_exception_translator.cpp
    src/platform/native_catch_frame.cpp
    src/platform/native_jump.cpp
    src/platform/native_scope_frame.cpp
    src/platform/address_access.cpp
    src/platform/native_stack_guard.cpp
    src/platform/thread_runtime.cpp
    src/platform/heap.cpp
    src/platform/critical_section.cpp
    src/platform/win32/render_backend.cpp
    src/platform/win32/render_commands.cpp
    src/platform/win32/clock.cpp
    src/platform/win32/threads.cpp
    src/platform/win32/files.cpp
    src/platform/win32/window.cpp
    src/platform/display_mode.cpp
    src/platform/resolutions.cpp
    src/platform/framepacing.cpp
    src/platform/perf_overlay.cpp
    src/platform/perf_capture.cpp
    src/platform/win32/input.cpp
    src/platform/win32/audio.cpp
)

# Native graphics commands share source effect descriptions, never a D3D shim.
target_sources(nfsmw_decomp PRIVATE
    src/platform/render/math.cpp
    src/platform/render/native.cpp
    src/platform/render/threaded_device.cpp
    src/platform/fixed_task_pool.cpp
    src/platform/win32/render_opengl.cpp
    src/platform/win32/render_vulkan.cpp
)
target_link_libraries(nfsmw_decomp PRIVATE Vulkan::Headers)

if(WIN32)
    target_sources(nfsmw_decomp PRIVATE
    src/platform/win32/runtime_compat.cpp
    src/platform/win32/collidewatch.cpp
    src/platform/win32/strmtrap.cpp
    src/platform/win32/crash.cpp
    src/platform/win32/watchdog.cpp
    )
else()
    # Vulkan, SDL/GL and POSIX use the host i386 SysV record layout. Keep the game's
    # Windows packing flags on game/data sources; graphics request records
    # explicitly retain any alignment required at that boundary.
    set_property(SOURCE
        src/platform/display_mode.cpp
        src/platform/resolutions.cpp
        src/platform/perf_overlay.cpp
        src/platform/render/native.cpp
        src/platform/render/threaded_device.cpp
        src/platform/fixed_task_pool.cpp
        src/platform/win32/render_opengl.cpp
        src/platform/win32/render_vulkan.cpp
        src/platform/linux/imports.cpp
        src/platform/linux/monitor_refresh.cpp
        src/platform/linux/process_startup.cpp
        src/platform/linux/runtime_compat.cpp
        src/platform/linux/thread_environment.cpp
        src/platform/linux/log.cpp
        src/platform/linux/paths.cpp
        APPEND PROPERTY COMPILE_OPTIONS -mno-ms-bitfields)
    target_sources(nfsmw_decomp PRIVATE
        src/platform/linux/monitor_refresh.cpp
        src/platform/linux/runtime_compat.cpp
        src/platform/linux/thread_environment.cpp
        src/platform/linux/imports.cpp
        src/platform/linux/diagnostics.cpp
    )
    find_library(NFSMW_SDL2 NAMES SDL2-2.0 SDL2 libSDL2-2.0.so.0 PATHS /usr/lib NO_DEFAULT_PATH REQUIRED)
    find_path(NFSMW_XRANDR_INCLUDE_DIR X11/extensions/Xrandr.h)
    if(NFSMW_XRANDR_INCLUDE_DIR)
        set_property(SOURCE src/platform/linux/monitor_refresh.cpp APPEND PROPERTY
            INCLUDE_DIRECTORIES "${NFSMW_XRANDR_INCLUDE_DIR}")
        set_property(SOURCE src/platform/linux/monitor_refresh.cpp APPEND PROPERTY
            COMPILE_DEFINITIONS NFSMW_HAVE_XRANDR_HEADERS=1)
    endif()
    target_link_libraries(nfsmw_decomp PUBLIC "${NFSMW_SDL2}" dl pthread)
endif()
