#include "platform/resolutions.h"
#include "platform/render.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include <algorithm>
#include <vector>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <SDL2/SDL.h>
#include "platform/linux/monitor_refresh.h"
#endif

namespace nfs::platform::resolutions {
namespace {
template <typename T>
T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
std::vector<Mode> modes;
unsigned desktopWidth = 640, desktopHeight = 480;
unsigned preferred = 0;
void ReadDesktop() {
#ifdef _WIN32
    DEVMODEA mode{};
    mode.dmSize = sizeof(mode);
    if (EnumDisplaySettingsA(nullptr, ENUM_CURRENT_SETTINGS, &mode) &&
        mode.dmPelsWidth > 0 && mode.dmPelsHeight > 0) {
        desktopWidth = mode.dmPelsWidth;
        desktopHeight = mode.dmPelsHeight;
    }
#else
    SDL_DisplayMode mode{};
    if (SDL_GetDesktopDisplayMode(0, &mode) == 0 && mode.w > 0 && mode.h > 0) {
        desktopWidth = static_cast<unsigned>(mode.w);
        desktopHeight = static_cast<unsigned>(mode.h);
    }
#endif
}
unsigned Find(unsigned width, unsigned height) {
    for (unsigned index = 0; index < modes.size(); ++index)
        if (modes[index].width == width && modes[index].height == height) return index;
    return preferred;
}
void EnsureList() {
    if (!modes.empty()) return;
    ReadDesktop();
    modes.push_back({desktopWidth, desktopHeight, 0});
    preferred = 0;
}
}

void Initialize(void* api, unsigned adapter) {
    modes.clear();
    ReadDesktop();
    const unsigned count = render::AdapterModeCount(api, adapter);
    for (unsigned index = 0; index < count; ++index) {
        render::DisplayMode mode{};
        if (render::EnumerateAdapterMode(api, adapter, index, &mode) != 0 ||
            !mode.width || !mode.height || mode.width > 0x7fffu || mode.height > 0xffffu) continue;
        auto found = std::find_if(modes.begin(), modes.end(), [&](const Mode& entry) {
            return entry.width == mode.width && entry.height == mode.height;
        });
        if (found == modes.end()) modes.push_back({mode.width, mode.height, mode.refreshRate});
        else found->refresh = std::max(found->refresh, mode.refreshRate);
    }
    std::sort(modes.begin(), modes.end(), [](const Mode& a, const Mode& b) {
        const auto areaA = static_cast<unsigned long long>(a.width) * a.height;
        const auto areaB = static_cast<unsigned long long>(b.width) * b.height;
        return areaA != areaB ? areaA < areaB : a.width != b.width ? a.width < b.width : a.height < b.height;
    });
    EnsureList();
    preferred = 0;
    preferred = Find(desktopWidth, desktopHeight);
    // Runtime settings contain an index; persistent settings contain dimensions.
    NFS_OBJ(data_0090181C) = preferred;
}
std::span<const Mode> List() { EnsureList(); return modes; }
unsigned DefaultIndex() { EnsureList(); return preferred; }
unsigned Normalize(unsigned index) { EnsureList(); return index < modes.size() ? index : preferred; }
Mode Get(unsigned index) { return List()[Normalize(index)]; }
unsigned DecodeStored(unsigned packed) {
    EnsureList();
    if (packed & 0x80000000u) return Find((packed >> 16) & 0x7fffu, packed & 0xffffu);
    // Migrate the six original indices by their original dimensions, never by the new ordering.
    constexpr unsigned legacy[6][2] = {{640,480},{800,600},{1024,768},{1280,960},{1280,1024},{1600,1200}};
    return packed < 6u ? Find(legacy[packed][0], legacy[packed][1]) : preferred;
}
unsigned EncodeStored(unsigned index) {
    const auto mode = Get(index);
    return 0x80000000u | (mode.width << 16) | mode.height;
}
unsigned CurrentRefresh() { return Get(NFS_OBJ(data_0090181C)).refresh; }
unsigned MonitorRefresh() {
#ifdef _WIN32
    MONITORINFOEXA monitor{};
    monitor.cbSize = sizeof(monitor);
    const HWND window = GetActiveWindow();
    DEVMODEA mode{};
    mode.dmSize = sizeof(mode);
    if (GetMonitorInfoA(MonitorFromWindow(window, MONITOR_DEFAULTTOPRIMARY), &monitor) &&
        EnumDisplaySettingsA(monitor.szDevice, ENUM_CURRENT_SETTINGS, &mode) &&
        mode.dmDisplayFrequency > 1) return mode.dmDisplayFrequency;
#else
    SDL_Window* window = SDL_GetKeyboardFocus();
    if (!window) window = SDL_GetMouseFocus();
    const int display = window ? SDL_GetWindowDisplayIndex(window) : 0;
    SDL_DisplayMode mode{};
    const unsigned fallback = display >= 0 && SDL_GetCurrentDisplayMode(display, &mode) == 0 &&
        mode.refresh_rate > 1 ? static_cast<unsigned>(mode.refresh_rate) : 60;
    return LinuxMonitorRefresh(window, display, fallback);
#endif
    return 60;
}
}
