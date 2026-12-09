#include "platform/window.h"
#include "core/config.h"
#include "core/log.h"
#include "platform/native_video_settings.h"
#include <algorithm>
#include <cstdlib>
#include <vector>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <SDL2/SDL.h>
#endif

namespace nfs::platform {
namespace { std::vector<NativeScreenResolution> screenResolutions; }
void RefreshNativeScreenResolutions(void* window) {
    screenResolutions.clear();
    const auto add=[](unsigned width,unsigned height) {
        if(width>=320 && height>=200 && width<=16384 && height<=16384)
            screenResolutions.push_back({width,height});
    };
#ifdef _WIN32
    MONITORINFOEXA monitor{};monitor.cbSize=sizeof(monitor);
    if(window && GetMonitorInfoA(MonitorFromWindow(static_cast<HWND>(window),MONITOR_DEFAULTTONEAREST),&monitor)) {
        DEVMODEA mode{};mode.dmSize=sizeof(mode);
        for(DWORD index=0;EnumDisplaySettingsExA(monitor.szDevice,index,&mode,0);++index)
            if(mode.dmBitsPerPel>=24)add(mode.dmPelsWidth,mode.dmPelsHeight);
        if(screenResolutions.empty() && EnumDisplaySettingsExA(monitor.szDevice,ENUM_CURRENT_SETTINGS,&mode,0))
            add(mode.dmPelsWidth,mode.dmPelsHeight);
    }
#else
    const int display=window?SDL_GetWindowDisplayIndex(static_cast<SDL_Window*>(window)):0;
    for(int index=0;display>=0 && index<SDL_GetNumDisplayModes(display);++index) {
        SDL_DisplayMode mode{};
        if(SDL_GetDisplayMode(display,index,&mode)==0)add(unsigned(mode.w),unsigned(mode.h));
    }
    if(screenResolutions.empty() && display>=0) {
        SDL_DisplayMode mode{};
        if(SDL_GetDesktopDisplayMode(display,&mode)==0)add(unsigned(mode.w),unsigned(mode.h));
    }
#endif
    std::sort(screenResolutions.begin(),screenResolutions.end(),[](const auto& a,const auto& b) {
        const auto areaA=static_cast<unsigned long long>(a.width)*a.height;
        const auto areaB=static_cast<unsigned long long>(b.width)*b.height;
        return areaA!=areaB ? areaA<areaB : a.width!=b.width ? a.width<b.width : a.height<b.height;
    });
    screenResolutions.erase(std::unique(screenResolutions.begin(),screenResolutions.end()),screenResolutions.end());
}
std::span<const NativeScreenResolution> NativeScreenResolutions(){return screenResolutions;}
}

namespace nfs::platform::window {
namespace {
#ifdef _WIN32
bool changedDisplay = false;
char changedDevice[CCHDEVICENAME]{};
void RestoreDisplay() {
    if (changedDisplay) ChangeDisplaySettingsExA(changedDevice, nullptr, nullptr, 0, nullptr);
    changedDisplay = false;
}
#endif
#ifndef _WIN32
int cursorBeforeBorderless = -1;
#endif
void* appliedWindow = nullptr;
ScreenMode appliedMode = ScreenMode::Windowed;
unsigned appliedWidth = 0, appliedHeight = 0;
}

void RestoreScreenMode() {
#ifndef _WIN32
    if (cursorBeforeBorderless >= 0) SDL_ShowCursor(cursorBeforeBorderless);
    cursorBeforeBorderless = -1;
#endif
#ifdef _WIN32
    RestoreDisplay();
#endif
    appliedWindow = nullptr;
    appliedWidth = appliedHeight = 0;
}

static bool TryScreenMode(void* window, unsigned width, unsigned height, ScreenMode mode) {
#ifdef _WIN32
    const auto hwnd = static_cast<HWND>(window);
    MONITORINFO monitor{sizeof(MONITORINFO)};
    if (!GetMonitorInfoA(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor)) return false;
    const bool exclusive = mode == ScreenMode::Fullscreen;
    if (changedDisplay) RestoreDisplay();
    if (exclusive) {
        MONITORINFOEXA info{};
        info.cbSize = sizeof(info);
        if (!GetMonitorInfoA(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &info)) return false;
        DEVMODEA display{};
        display.dmSize = sizeof(display);
        display.dmPelsWidth = width;
        display.dmPelsHeight = height;
        display.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT;
        if (ChangeDisplaySettingsExA(info.szDevice, &display, nullptr, CDS_FULLSCREEN, nullptr) != DISP_CHANGE_SUCCESSFUL)
            return false;
        lstrcpynA(changedDevice, info.szDevice, CCHDEVICENAME);
        changedDisplay = true;
        static const bool restoreRegistered = std::atexit(RestoreDisplay) == 0;
        (void)restoreRegistered;
        GetMonitorInfoA(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor);
    }
    const DWORD style = WS_VISIBLE | (mode == ScreenMode::Windowed ? WS_OVERLAPPEDWINDOW : WS_POPUP);
    SetLastError(0);
    if (!SetWindowLongA(hwnd, GWL_STYLE, style) && GetLastError()) return false;
    RECT rect{0, 0, static_cast<LONG>(width), static_cast<LONG>(height)};
    int x = monitor.rcMonitor.left, y = monitor.rcMonitor.top;
    if (mode == ScreenMode::Windowed) {
        AdjustWindowRect(&rect, style, FALSE);
        x += ((monitor.rcMonitor.right - x) - (rect.right - rect.left)) / 2;
        y += ((monitor.rcMonitor.bottom - y) - (rect.bottom - rect.top)) / 2;
    } else if (mode == ScreenMode::Borderless) {
        rect.right = monitor.rcMonitor.right - x;
        rect.bottom = monitor.rcMonitor.bottom - y;
    }
    if (!SetWindowPos(hwnd, HWND_NOTOPMOST, x, y, rect.right - rect.left,
                      rect.bottom - rect.top, SWP_FRAMECHANGED | SWP_NOACTIVATE)) return false;
#else
    auto* sdl = static_cast<SDL_Window*>(window);
    if (SDL_SetWindowFullscreen(sdl, 0) != 0) return false;
    if (mode == ScreenMode::Fullscreen) {
        SDL_DisplayMode requested{}, closest{};
        requested.w = static_cast<int>(width);
        requested.h = static_cast<int>(height);
        const int display = SDL_GetWindowDisplayIndex(sdl);
        if (display < 0 || !SDL_GetClosestDisplayMode(display, &requested, &closest) ||
            closest.w!=requested.w || closest.h!=requested.h ||
            SDL_SetWindowDisplayMode(sdl, &closest) != 0 ||
            SDL_SetWindowFullscreen(sdl, SDL_WINDOW_FULLSCREEN) != 0) {
            LogError("Fullscreen switch failed: %s", SDL_GetError());
            return false;
        }
    } else if (mode == ScreenMode::Borderless) {
        if (SDL_SetWindowFullscreen(sdl, SDL_WINDOW_FULLSCREEN_DESKTOP) != 0) return false;
    } else {
        SDL_SetWindowBordered(sdl, SDL_TRUE);
        SDL_SetWindowSize(sdl, static_cast<int>(width), static_cast<int>(height));
        SDL_SetWindowPosition(sdl, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    }
#endif
    return true;
}

bool ApplyScreenMode(void* window, unsigned width, unsigned height) {
    if (!window || !width || !height) return false;
    ScreenMode mode = ConfiguredScreenMode();
    if (window == appliedWindow && mode == appliedMode &&
        width == appliedWidth && height == appliedHeight) return true;
    if (!TryScreenMode(window, width, height, mode)) {
        LogError("Screen mode switch rejected; restoring previous mode");
        mode = appliedWindow == window ? appliedMode : ScreenMode::Windowed;
        if(appliedWindow==window) {
            width=appliedWidth;height=appliedHeight;
#if defined(__x86_64__)
            if(!SaveScreenResolution(width,height))return false;
#endif
        }
        if (!TryScreenMode(window, width, height, mode) || !SaveScreenMode(mode)) return false;
    }
#ifndef _WIN32
    if (mode == ScreenMode::Borderless) {
        if (cursorBeforeBorderless < 0) cursorBeforeBorderless = SDL_ShowCursor(SDL_QUERY);
        // The i686 game draws its own pointer. Native FE uses the OS cursor.
#ifdef __x86_64__
        SDL_ShowCursor(SDL_ENABLE);
#else
        SDL_ShowCursor(SDL_DISABLE);
#endif
    } else if (cursorBeforeBorderless >= 0) {
        SDL_ShowCursor(cursorBeforeBorderless);
        cursorBeforeBorderless = -1;
    }
#endif
    appliedWindow = window;
    appliedMode = mode;
    appliedWidth = width;
    appliedHeight = height;
    LogInfo("Screen mode applied: %s, render resolution=%ux%u",
            mode == ScreenMode::Fullscreen ? "fullscreen" :
            mode == ScreenMode::Borderless ? "borderless" : "windowed", width, height);
    return true;
}
} // namespace nfs::platform::window
