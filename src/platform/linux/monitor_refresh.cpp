#include "platform/linux/monitor_refresh.h"

#include <SDL2/SDL.h>

#if defined(NFSMW_HAVE_XRANDR_HEADERS) && defined(SDL_VIDEO_DRIVER_X11) && !defined(SDL2COMPAT_DISABLE_X11)
#include <SDL2/SDL_syswm.h>
#include <X11/extensions/Xrandr.h>
#include <algorithm>
#include <chrono>
#include <cstdint>
#include <dlfcn.h>
#include <limits>

namespace nfs::platform::resolutions {
namespace {
bool Multiply(std::uint64_t a, std::uint64_t b, std::uint64_t& result) {
    if (b && a > std::numeric_limits<std::uint64_t>::max() / b) return false;
    result = a * b;
    return true;
}

unsigned ModeRefresh(const XRRModeInfo& mode) {
    std::uint64_t numerator = mode.dotClock, denominator;
    if (!numerator || !mode.hTotal || !mode.vTotal ||
        !Multiply(mode.hTotal, mode.vTotal, denominator)) return 0;
    if ((mode.modeFlags & RR_DoubleScan) && !Multiply(denominator, 2, denominator)) return 0;
    if ((mode.modeFlags & RR_Interlace) && !Multiply(numerator, 2, numerator)) return 0;
    const auto rate = numerator / denominator;
    const auto rounded = rate + (numerator % denominator >= denominator / 2 + denominator % 2);
    return rounded > 1 && rounded <= std::numeric_limits<unsigned>::max()
        ? static_cast<unsigned>(rounded) : 0;
}

std::uint64_t Overlap(const SDL_Rect& bounds, const XRRCrtcInfo& crtc) {
    const auto left = std::max<std::int64_t>(bounds.x, crtc.x);
    const auto top = std::max<std::int64_t>(bounds.y, crtc.y);
    const auto right = std::min<std::int64_t>(std::int64_t(bounds.x) + bounds.w,
                                            std::int64_t(crtc.x) + crtc.width);
    const auto bottom = std::min<std::int64_t>(std::int64_t(bounds.y) + bounds.h,
                                             std::int64_t(crtc.y) + crtc.height);
    return right > left && bottom > top ? std::uint64_t(right - left) * (bottom - top) : 0;
}

struct RandR {
    void* x11 = dlopen("libX11.so.6", RTLD_NOW | RTLD_LOCAL);
    void* randr = dlopen("libXrandr.so.2", RTLD_NOW | RTLD_LOCAL);
    decltype(&XGetWindowAttributes) attributes = Load<decltype(attributes)>(x11, "XGetWindowAttributes");
    decltype(&XRRQueryExtension) extension = Load<decltype(extension)>(randr, "XRRQueryExtension");
    decltype(&XRRQueryVersion) version = Load<decltype(version)>(randr, "XRRQueryVersion");
    decltype(&XRRGetScreenResourcesCurrent) resources = Load<decltype(resources)>(randr, "XRRGetScreenResourcesCurrent");
    decltype(&XRRFreeScreenResources) freeResources = Load<decltype(freeResources)>(randr, "XRRFreeScreenResources");
    decltype(&XRRGetCrtcInfo) crtc = Load<decltype(crtc)>(randr, "XRRGetCrtcInfo");
    decltype(&XRRFreeCrtcInfo) freeCrtc = Load<decltype(freeCrtc)>(randr, "XRRFreeCrtcInfo");

    template <class T> static T Load(void* library, const char* name) {
        return library ? reinterpret_cast<T>(dlsym(library, name)) : nullptr;
    }
    ~RandR() {
        if (randr) dlclose(randr);
        if (x11) dlclose(x11);
    }
    unsigned Read(Display* display, Window window, const SDL_Rect& bounds) const {
        if (!attributes || !extension || !version || !resources || !freeResources || !crtc || !freeCrtc)
            return 0;
        int event, error, major = 1, minor = 3;
        XWindowAttributes windowAttributes{};
        if (!extension(display, &event, &error) || !version(display, &major, &minor) ||
            major < 1 || (major == 1 && minor < 3) ||
            !attributes(display, window, &windowAttributes)) return 0;
        auto* modes = resources(display, windowAttributes.root);
        if (!modes) return 0;
        std::uint64_t bestArea = 0;
        unsigned rate = 0;
        bool ambiguous = false;
        for (int index = 0; index < modes->ncrtc; ++index) {
            auto* current = crtc(display, modes, modes->crtcs[index]);
            if (!current) continue;
            const auto area = current->mode ? Overlap(bounds, *current) : 0;
            if (area && area >= bestArea) {
                unsigned currentRate = 0;
                for (int mode = 0; mode < modes->nmode; ++mode)
                    if (modes->modes[mode].id == current->mode) {
                        currentRate = ModeRefresh(modes->modes[mode]);
                        break;
                    }
                if (area == bestArea) {
                    if (currentRate != rate) ambiguous = true;
                } else {
                    bestArea = area;
                    ambiguous = false;
                    rate = currentRate;
                }
            }
            freeCrtc(current);
        }
        freeResources(modes);
        return ambiguous ? 0 : rate;
    }
};
}

unsigned LinuxMonitorRefresh(void* opaque, int display, unsigned fallback) {
    auto* window = static_cast<SDL_Window*>(opaque);
    SDL_Rect bounds{};
    if (!window || display < 0 || SDL_GetDisplayBounds(display, &bounds) != 0 ||
        bounds.w <= 0 || bounds.h <= 0) return fallback;
    SDL_SysWMinfo info{};
    SDL_VERSION(&info.version);
    if (!SDL_GetWindowWMInfo(window, &info) || info.subsystem != SDL_SYSWM_X11 ||
        !info.info.x11.display || !info.info.x11.window) return fallback;

    using Clock = std::chrono::steady_clock;
    struct Cache {
        Uint32 windowId = 0;
        Display* nativeDisplay = nullptr;
        Window nativeWindow = 0;
        int display = -1;
        SDL_Rect bounds{};
        Clock::time_point checked{};
        unsigned rate = 0;
    };
    static Cache cache;
    const auto now = Clock::now();
    const auto id = SDL_GetWindowID(window);
    if (cache.windowId != id || cache.nativeDisplay != info.info.x11.display ||
        cache.nativeWindow != info.info.x11.window || cache.display != display ||
        cache.bounds.x != bounds.x || cache.bounds.y != bounds.y ||
        cache.bounds.w != bounds.w || cache.bounds.h != bounds.h ||
        now - cache.checked >= std::chrono::seconds(1)) {
        static RandR randr;
        cache.windowId = id;
        cache.nativeDisplay = info.info.x11.display;
        cache.nativeWindow = info.info.x11.window;
        cache.display = display;
        cache.bounds = bounds;
        cache.checked = now;
        cache.rate = randr.Read(info.info.x11.display, info.info.x11.window, bounds);
    }
    return cache.rate ? cache.rate : fallback;
}
}
#else
namespace nfs::platform::resolutions {
unsigned LinuxMonitorRefresh(void*, int, unsigned fallback) { return fallback; }
}
#endif
