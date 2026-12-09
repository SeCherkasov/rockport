#if defined(__x86_64__)
#include "platform/resolutions.h"
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <SDL2/SDL.h>
#include "platform/linux/monitor_refresh.h"
#endif

namespace nfs::platform::resolutions {
unsigned MonitorRefresh() {
#if defined(_WIN32)
    MONITORINFOEXA monitor{};
    monitor.cbSize = sizeof(monitor);
    const HWND window = GetActiveWindow();
    DEVMODEA mode{};
    mode.dmSize = sizeof(mode);
    if (GetMonitorInfoA(MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY), &monitor) &&
        EnumDisplaySettingsA(monitor.szDevice, ENUM_CURRENT_SETTINGS, &mode) &&
        mode.dmDisplayFrequency > 1) return mode.dmDisplayFrequency;
    return 60;
#else
    SDL_Window* window = SDL_GetKeyboardFocus();
    if (!window) window = SDL_GetMouseFocus();
    const int display = window ? SDL_GetWindowDisplayIndex(window) : 0;
    SDL_DisplayMode mode{};
    const unsigned fallback = display >= 0 && SDL_GetCurrentDisplayMode(display, &mode) == 0 &&
        mode.refresh_rate > 1 ? static_cast<unsigned>(mode.refresh_rate) : 60;
    return LinuxMonitorRefresh(window, display, fallback);
#endif
}
} // namespace nfs::platform::resolutions
#endif
