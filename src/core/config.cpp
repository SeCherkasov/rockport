#include "core/config.h"

#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cerrno>
#include <string>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <io.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

#include "core/log.h"
#include "core/paths.h"
#if defined(__x86_64__)
#include "platform/native_video_settings.h"
#endif

namespace nfs {
namespace {

constexpr const char* kFileName = NFS_CONFIG_NAME;

// Watch ranges. Four is not a shortage: each one costs two exceptions on every
// write to the pages it covers, and a run with four armed is already slow.
struct Range {
    unsigned lo;
    unsigned hi;
};
constexpr unsigned kMaxWatches = 4;
Range    g_watch[kMaxWatches];
unsigned g_watch_count = 0;

// Milliseconds between samples of the main thread; zero means no sampling.
unsigned g_profile_ms = 0;

// Depth, in thousandths, from which a world contact is worth a line in the
// log; -1 means the watch is off.
int g_collide_milli = -1;

// Whether the stream trap of platform/win32/strmtrap.h is armed; off unless
// the file says `strmtrap`.
bool g_strmtrap = false;
bool g_perf_overlay = false;
bool g_perf_capture = false;
bool g_perf_frames = false;
int g_compute_workers = -1;
bool g_network_menu = false;
GraphicsProfile g_graphics_profile = GraphicsProfile::PC;
unsigned g_shadow_resolution = 2048;
int g_gamma_percent = 100;
int g_brightness_percent = 100;
bool g_motion_blur = true;
unsigned g_gamepad_icons = 1;
unsigned g_left_deadzone = 10, g_right_deadzone = 10;
bool g_vsync = true;
constexpr int kDefaultFpsLimit = 60;
int g_fps_limit = kDefaultFpsLimit;
constexpr RenderBackend kDefaultRenderBackend = RenderBackend::Vulkan;
RenderBackend g_render_backend = kDefaultRenderBackend;
#ifdef NFS_NATIVE_LINUX
constexpr ScreenMode kDefaultScreenMode = ScreenMode::Windowed;
#else
constexpr ScreenMode kDefaultScreenMode = ScreenMode::Fullscreen;
#endif
ScreenMode g_screen_mode = kDefaultScreenMode;
unsigned g_screen_width=1280,g_screen_height=720;
bool g_video_editing = false;
VideoOptions g_video_original{};
VideoOptions g_video_draft{};
int g_anti_aliasing=-1,g_texture_filtering=-1,g_visual_treatment=-1;
int g_native_video_details[8]{-1,-1,-1,-1,-1,-1,-1,-1};
int g_native_performance_level=-1;
constexpr const char* kNativeDetailNames[]{"world_lod","car_lod","shadow_detail","road_reflection",
    "car_reflection","car_reflection_update","rain","overbright"};
constexpr unsigned kNativeDetailMaximum[]{3,1,2,3,3,1,1,1};

VideoOptions CurrentVideoOptions() {
    VideoOptions result{g_screen_mode, g_graphics_profile, g_perf_overlay,
        g_shadow_resolution, g_motion_blur, g_vsync, g_fps_limit,
        g_gamma_percent, g_brightness_percent};
    result.screenWidth=g_screen_width;result.screenHeight=g_screen_height;
#if defined(__x86_64__)
    result.antiAliasingQuality=std::min(platform::ReadNativeAntiAliasingQuality(),3u);
    result.visualTreatment=platform::ReadNativeVisualTreatmentEnabled();
    result.textureFiltering=std::min(platform::ReadNativeTextureFilteringLevel(),2u);
    result.levelOfDetail=platform::ReadNativePerformanceLevel();
    result.worldLod=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::WorldLod);
    result.carLod=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarLod);
    result.shadowDetail=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::ShadowDetail);
    result.roadReflection=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::RoadReflection);
    result.carReflection=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarReflection);
    result.carReflectionUpdate=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::CarReflectionUpdate);
    result.rain=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::Rain)!=0;
    result.overBright=platform::ReadNativeVideoDetail(platform::NativeVideoDetail::OverBright)!=0;
#endif
    return result;
}

bool ValidVideoOptions(const VideoOptions& options);

void ApplyVideoOptions(const VideoOptions& options) {
    g_screen_mode = options.screenMode;
    g_screen_width=options.screenWidth;g_screen_height=options.screenHeight;
    g_graphics_profile = options.graphicsProfile;
    g_perf_overlay = options.perfOverlay;
    g_shadow_resolution = options.shadowResolution;
    g_motion_blur = options.motionBlur;
    g_vsync = options.vsync;
    g_fps_limit = options.fpsLimit;
    g_gamma_percent = options.gammaPercent;
    g_brightness_percent = options.brightnessPercent;
    g_anti_aliasing=options.antiAliasingQuality;
    g_texture_filtering=options.textureFiltering;
    g_visual_treatment=options.visualTreatment;
    g_native_performance_level=int(options.levelOfDetail);
    const unsigned details[]{options.worldLod,options.carLod,options.shadowDetail,options.roadReflection,
        options.carReflection,options.carReflectionUpdate,unsigned(options.rain),unsigned(options.overBright)};
    for(unsigned i=0;i<8;++i)g_native_video_details[i]=int(details[i]);
}
const char* ScreenModeName(ScreenMode mode) {
    switch (mode) {
    case ScreenMode::Fullscreen: return "fullscreen";
    case ScreenMode::Borderless: return "borderless";
    case ScreenMode::Windowed: return "windowed";
    }
    return nullptr;
}

const char* GraphicsProfileName(GraphicsProfile profile) {
    switch (profile) {
    case GraphicsProfile::PC: return "pc";
    case GraphicsProfile::Xbox360: return "xbox360";
    case GraphicsProfile::Enhanced: return "enhanced";
    }
    return nullptr;
}

bool ValidVideoOptions(const VideoOptions& options) {
    return ScreenModeName(options.screenMode) && GraphicsProfileName(options.graphicsProfile) &&
        options.screenWidth>=320 && options.screenWidth<=16384 &&
        options.screenHeight>=200 && options.screenHeight<=16384 &&
        (options.shadowResolution == 1024 || options.shadowResolution == 2048 || options.shadowResolution == 4096) &&
        (options.fpsLimit == -1 || options.fpsLimit == 0 || (options.fpsLimit >= 30 && options.fpsLimit <= 1000)) &&
        options.gammaPercent >= 50 && options.gammaPercent <= 150 &&
        options.brightnessPercent >= 50 && options.brightnessPercent <= 150 &&
        options.antiAliasingQuality<=3 && options.textureFiltering<=2 &&
        options.levelOfDetail>=1 && options.levelOfDetail<=5 && options.worldLod<=3 && options.carLod<=1 &&
        options.shadowDetail<=2 && options.roadReflection<=3 && options.carReflection<=3 && options.carReflectionUpdate<=1;
}

// An address range, 0x-prefixed, lo-hi or a single address. Returns false on
// anything unparsable so the caller can point at the line instead of quietly
// ignoring it.
bool ParseRange(const char* token, Range* out) {
    if (token[0] != '0' || (token[1] != 'x' && token[1] != 'X')) {
        return false;
    }
    char* end = nullptr;
    const unsigned long lo = std::strtoul(token, &end, 16);
    if (end == token) {
        return false;
    }
    unsigned long hi = lo;
    if (*end == '-') {
        const char* rest = end + 1;
        hi = std::strtoul(rest, &end, 16);
        if (end == rest) {
            return false;
        }
    }
    if (*end != '\0' || hi < lo) {
        return false;
    }
    out->lo = static_cast<unsigned>(lo);
    out->hi = static_cast<unsigned>(hi);
    return true;
}

void ParseWatch(char** saved, unsigned number) {
    // Several ranges may follow one keyword.
    bool any = false;
    for (const char* token = strtok_r(nullptr, " \t\r\n", saved); token != nullptr;
         token = strtok_r(nullptr, " \t\r\n", saved)) {
        Range range{};
        if (!ParseRange(token, &range)) {
            LogWarn("%s:%u: не разобран \"%s\"", kFileName, number, token);
            continue;
        }
        any = true;
        if (g_watch_count >= kMaxWatches) {
            LogError("%s:%u: диапазонов watch больше %u, \"%s\" не взят",
                     kFileName, number, kMaxWatches, token);
            continue;
        }
        g_watch[g_watch_count++] = range;
    }
    if (!any) {
        LogWarn("%s:%u: у \"watch\" нет ни одного значения", kFileName, number);
    }
}

void ParseLine(char* line, unsigned number) {
    if (char* comment = std::strchr(line, '#')) {
        *comment = '\0';
    }

    char* saved = nullptr;
    const char* keyword = strtok_r(line, " \t\r\n", &saved);
    if (keyword == nullptr) {
        return;
    }

    if (std::strcmp(keyword, "gamepad_icons") == 0 ||
        std::strcmp(keyword, "left_stick_deadzone") == 0 ||
        std::strcmp(keyword, "right_stick_deadzone") == 0 ||
        std::strcmp(keyword, "fps_limit") == 0 ||
        std::strcmp(keyword, "screen_gamma") == 0 ||
        std::strcmp(keyword, "screen_brightness") == 0) {
        const char* value = strtok_r(nullptr, " \t\r\n", &saved);
        const char* extra = strtok_r(nullptr, " \t\r\n", &saved);
        char* end = nullptr;
        const bool fps = std::strcmp(keyword, "fps_limit") == 0;
        if (fps && value && !extra && std::strcmp(value, "auto") == 0) {
            g_fps_limit = -1;
            return;
        }
        if (fps && value && !extra && std::strcmp(value, "unlimited") == 0) {
            g_fps_limit = 0;
            return;
        }
        const long numberValue = value ? std::strtol(value, &end, 10) : 0;
        bool valid = value && *value && end && !*end && !extra;
        if (std::strcmp(keyword, "gamepad_icons") == 0) {
            valid = valid && numberValue >= 1 && numberValue <= 4;
            if (valid) g_gamepad_icons = static_cast<unsigned>(numberValue);
        } else if (fps) {
            valid = valid && (numberValue == -1 || numberValue == 0 ||
                (numberValue >= 30 && numberValue <= 1000));
            if (valid) g_fps_limit = static_cast<int>(numberValue);
        } else if (std::strcmp(keyword, "screen_gamma") == 0 || std::strcmp(keyword, "screen_brightness") == 0) {
            valid = valid && numberValue >= 50 && numberValue <= 150;
            if (valid) (std::strcmp(keyword, "screen_gamma") == 0 ?
                g_gamma_percent : g_brightness_percent) = static_cast<int>(numberValue);
        } else {
            valid = valid && numberValue >= 0 && numberValue <= 50;
            if (valid) (std::strcmp(keyword, "left_stick_deadzone") == 0 ?
                g_left_deadzone : g_right_deadzone) = static_cast<unsigned>(numberValue);
        }
        if (!valid) LogWarn("%s:%u: invalid %s value", kFileName, number, keyword);
    } else if (std::strcmp(keyword, "screen_resolution") == 0) {
        const char* width=strtok_r(nullptr," \t\r\n",&saved);
        const char* height=strtok_r(nullptr," \t\r\n",&saved);
        char* widthEnd=nullptr;char* heightEnd=nullptr;
        const long w=width?std::strtol(width,&widthEnd,10):0;
        const long h=height?std::strtol(height,&heightEnd,10):0;
        if(width && height && widthEnd && !*widthEnd && heightEnd && !*heightEnd &&
           w>=320 && w<=16384 && h>=200 && h<=16384 && !strtok_r(nullptr," \t\r\n",&saved)) {
            g_screen_width=unsigned(w);g_screen_height=unsigned(h);
        } else LogWarn("%s:%u: screen_resolution requires width height",kFileName,number);
    } else if (std::strcmp(keyword, "compute_workers") == 0) {
        const char* value = strtok_r(nullptr, " \t\r\n", &saved);
        const char* extra = strtok_r(nullptr, " \t\r\n", &saved);
        if (value && !extra && std::strcmp(value, "auto") == 0) g_compute_workers = -1;
        else if (value && !extra && value[0] >= '0' && value[0] <= '7' && !value[1])
            g_compute_workers = value[0]-'0';
        else LogWarn("%s:%u: compute_workers requires auto or 0..7", kFileName, number);
    } else if (std::strcmp(keyword, "shadow_resolution") == 0) {
        const char* value = strtok_r(nullptr, " \t\r\n", &saved);
        const char* extra = strtok_r(nullptr, " \t\r\n", &saved);
        if (value && !extra && std::strcmp(value, "pc") == 0) g_shadow_resolution = 1024;
        else if (value && !extra && std::strcmp(value, "xbox") == 0) g_shadow_resolution = 2048;
        else if (value && !extra && std::strcmp(value, "ultra") == 0) g_shadow_resolution = 4096;
        else LogWarn("%s:%u: shadow_resolution requires pc, xbox or ultra", kFileName, number);
    } else if (std::strcmp(keyword,"quality")==0 ||
        std::any_of(std::begin(kNativeDetailNames),std::end(kNativeDetailNames),[&](const char* name){return std::strcmp(keyword,name)==0;})) {
        const bool quality=std::strcmp(keyword,"quality")==0;
        unsigned index=0;
        if(!quality)while(std::strcmp(keyword,kNativeDetailNames[index])!=0)++index;
        const char* value=strtok_r(nullptr," \t\r\n",&saved);
        const char* extra=strtok_r(nullptr," \t\r\n",&saved);char* end=nullptr;
        const long parsed=value?std::strtol(value,&end,10):-1;
        const unsigned maximum=quality?5:kNativeDetailMaximum[index];
        if(value&&*value&&end&&!*end&&!extra&&parsed>=(quality?1:0)&&parsed<=long(maximum))
            (quality?g_native_performance_level:g_native_video_details[index])=int(parsed);
        else LogWarn("%s:%u: %s requires %u..%u",kFileName,number,keyword,quality?1u:0u,maximum);
    } else if (std::strcmp(keyword,"visual_treatment")==0) {
        const char* value=strtok_r(nullptr," \t\r\n",&saved);
        if(value && (std::strcmp(value,"0")==0 || std::strcmp(value,"1")==0) &&
           !strtok_r(nullptr," \t\r\n",&saved))g_visual_treatment=value[0]-'0';
        else LogWarn("%s:%u: visual_treatment requires 0 or 1",kFileName,number);
    } else if(std::strcmp(keyword,"anti_aliasing")==0||std::strcmp(keyword,"texture_filtering")==0) {
        const char* value=strtok_r(nullptr," \t\r\n",&saved);
        const char* extra=strtok_r(nullptr," \t\r\n",&saved);char* end=nullptr;
        const long parsed=value?std::strtol(value,&end,10):-1;
        const int maximum=std::strcmp(keyword,"anti_aliasing")==0?3:2;
        if(value&&*value&&end&&!*end&&!extra&&parsed>=0&&parsed<=maximum)
            (maximum==3?g_anti_aliasing:g_texture_filtering)=int(parsed);
        else LogWarn("%s:%u: %s requires 0..%d",kFileName,number,keyword,maximum);
    } else if (std::strcmp(keyword, "graphics_profile") == 0) {
        const char* value = strtok_r(nullptr, " \t\r\n", &saved);
        const char* extra = strtok_r(nullptr, " \t\r\n", &saved);
        if (value && !extra && std::strcmp(value, "pc") == 0) g_graphics_profile = GraphicsProfile::PC;
        else if (value && !extra && std::strcmp(value, "xbox360") == 0) g_graphics_profile = GraphicsProfile::Xbox360;
        else if (value && !extra && std::strcmp(value, "enhanced") == 0) g_graphics_profile = GraphicsProfile::Enhanced;
        else LogWarn("%s:%u: graphics_profile requires pc, xbox360 or enhanced", kFileName, number);
    } else if (std::strcmp(keyword, "sim_rate") == 0) {
        LogInfo("%s:%u: obsolete sim_rate ignored; physics uses its fixed step", kFileName, number);
    } else if (std::strcmp(keyword, "console_gamma") == 0) {
        // Retired option: old configuration files remain readable.
    } else if (std::strcmp(keyword, "motion_blur") == 0 ||
               std::strcmp(keyword, "vsync") == 0) {
        const char* value = strtok_r(nullptr, " \t\r\n", &saved);
        const char* extra = strtok_r(nullptr, " \t\r\n", &saved);
        if (value && !extra && (std::strcmp(value, "0") == 0 || std::strcmp(value, "1") == 0)) {
            if (std::strcmp(keyword, "vsync") == 0) g_vsync = value[0] == '1';
            else g_motion_blur = value[0] == '1';
        } else LogWarn("%s:%u: %s requires 0 or 1", kFileName, number, keyword);
    } else if (std::strcmp(keyword, "perf_overlay") == 0 || std::strcmp(keyword, "perf_capture") == 0 ||
               std::strcmp(keyword, "perf_frames") == 0 || std::strcmp(keyword, "network_menu") == 0) {
        const char* value = strtok_r(nullptr, " \t\r\n", &saved);
        const char* extra = strtok_r(nullptr, " \t\r\n", &saved);
        if (value && !extra && (std::strcmp(value, "0") == 0 || std::strcmp(value, "1") == 0)) {
            if (std::strcmp(keyword, "perf_overlay") == 0) g_perf_overlay = value[0] == '1';
            else if (std::strcmp(keyword, "perf_capture") == 0) g_perf_capture = value[0] == '1';
            else if (std::strcmp(keyword, "perf_frames") == 0) g_perf_frames = value[0] == '1';
            else g_network_menu = value[0] == '1';
        } else LogWarn("%s:%u: %s requires 0 or 1", kFileName, number, keyword);
    } else if (std::strcmp(keyword, "screen_mode") == 0) {
        const char* value = strtok_r(nullptr, " \t\r\n", &saved);
        const char* extra = strtok_r(nullptr, " \t\r\n", &saved);
        bool valid = false;
        for (auto mode : {ScreenMode::Fullscreen, ScreenMode::Borderless, ScreenMode::Windowed}) {
            if (value && !extra && std::strcmp(value, ScreenModeName(mode)) == 0) {
                g_screen_mode = mode;
                valid = true;
            }
        }
        if (!valid) LogWarn("%s:%u: screen_mode requires fullscreen, borderless or windowed", kFileName, number);
    } else if (std::strcmp(keyword, "renderer") == 0) {
        const char* value = strtok_r(nullptr, " \t\r\n", &saved);
        const char* extra = strtok_r(nullptr, " \t\r\n", &saved);
        if (extra == nullptr && value != nullptr && std::strcmp(value, "vulkan") == 0) {
            g_render_backend = RenderBackend::Vulkan;
        } else if (extra == nullptr && value != nullptr && std::strcmp(value, "opengl") == 0) {
            g_render_backend = RenderBackend::OpenGL;
        } else {
            g_render_backend = RenderBackend::Invalid;
            LogError("%s:%u: renderer requires vulkan or opengl", kFileName, number);
        }
    } else if (std::strcmp(keyword, "watch") == 0) {
        ParseWatch(&saved, number);
    } else if (std::strcmp(keyword, "profile") == 0) {
        const char* const value = strtok_r(nullptr, " \t\r\n", &saved);
        if (value == nullptr) {
            LogWarn("%s:%u: у \"profile\" нет ни одного значения",
                    kFileName, number);
            return;
        }
        const long interval = std::strtol(value, nullptr, 10);
        // Below a millisecond the sampler spends more time suspending the
        // thread than the thread spends running between samples, and the
        // measurement starts describing the sampler.
        if (interval < 1 || interval > 1000) {
            LogWarn("%s:%u: шаг \"%s\" вне 1..1000 мс, не взят",
                    kFileName, number, value);
            return;
        }
        g_profile_ms = static_cast<unsigned>(interval);
    } else if (std::strcmp(keyword, "collide") == 0) {
        const char* const value = strtok_r(nullptr, " \t\r\n", &saved);
        // A bare `collide` means every contact, which is the same as zero.
        long depth = 0;
        if (value != nullptr) {
            depth = std::strtol(value, nullptr, 10);
        }
        if (depth < 0 || depth > 100000) {
            LogWarn("%s:%u: порог \"%s\" вне 0..100000 тысячных, не взят",
                    kFileName, number, value);
            return;
        }
        g_collide_milli = static_cast<int>(depth);
    } else if (std::strcmp(keyword, "strmtrap") == 0) {
        g_strmtrap = true;
    } else {
        LogWarn("%s:%u: непонятное слово \"%s\", строка пропущена",
                kFileName, number, keyword);
    }
}

// Written once, with every rule commented out, so that the syntax is at hand
// at the moment it is needed -- when the game has just crashed.
void WriteTemplate(const char* path) {
    FILE* file = std::fopen(path, "wb");
    if (file == nullptr) {
        return;
    }
    std::fputs(
        "# " NFS_CONFIG_NAME " - startup settings and diagnostics.\n"
        "#\n"
        "# Read at startup, no rebuild needed.\n"
        "#   renderer vulkan               vulkan or opengl\n"
        "#   screen_mode windowed          fullscreen, borderless or windowed\n"
        "#   screen_resolution 1280 720     Render width and height, chosen in Options Video\n"
        "#   perf_overlay 1                FPS/frame ms, process memory, optional GPU stats (0 disables)\n"
        "#   perf_capture 0                Bounded CPU/GPU attribution capture (0/1), default off\n"
        "#   perf_frames 0                 Bounded present samples, shutdown log dump (0/1), default off\n"
        "#   compute_workers auto          Startup compute pool: auto or 0..7, bounded by affinity\n"
        "#   network_menu 0                Show LAN Game and Online main-menu entries (0/1), default off\n"
        "#   graphics_profile pc           pc, xbox360 or enhanced; applied after resource preparation\n"
        "#   shadow_resolution xbox        pc (1024), xbox (2048), ultra (4096); aspect scaling is automatic\n"
        "#   screen_gamma 100              Display gamma, 50..150 percent\n"
        "#   anti_aliasing 0               Native PC quality index 0..3, limited by the adapter\n"
        "#   visual_treatment 1            0 Low, 1 High\n"
        "#   texture_filtering 0           0 bilinear, 1 trilinear, 2 anisotropic\n"
        "#   screen_brightness 100         Display brightness, 50..150 percent\n"
        "#   gamepad_icons 1               1 Xbox, 2 PlayStation, 3 stock icons, 4 Nintendo Switch\n"
        "#   left_stick_deadzone 10        0..50 percent\n"
        "#   right_stick_deadzone 10       0..50 percent\n"
        "#   vsync 1                       Synchronize presentation with the monitor (0/1)\n"
        "#   fps_limit 60                  auto (active monitor), unlimited, or 30..1000 FPS\n"
        "#   motion_blur 1                 Allow game motion blur (0/1), default on\n"
        "#\n"
        "#   watch 0x009383b0-0x0093862f   name every write into the range\n"
        "#   profile 5                     sample the main thread every 5 ms\n"
        "#   collide 0                     log every accepted world contact\n"
        "#   strmtrap                      check every stream handle\n",
        file);
    std::fclose(file);
}

}  // namespace

void LoadConfig() {
    // Reset first: the rules live in file-scope variables, and a second call
    // has to replace what the first one read rather than add to it.
    g_watch_count = 0;
    g_profile_ms = 0;
    g_collide_milli = -1;
    g_strmtrap = false;
    g_perf_overlay = false;
    g_perf_capture = false;
    g_perf_frames = false;
    g_compute_workers = -1;
    g_network_menu = false;
    g_graphics_profile = GraphicsProfile::PC;
    g_shadow_resolution = 2048;
    g_gamma_percent = 100;
    g_brightness_percent = 100;
    g_video_editing = false;
    g_motion_blur = true;
    g_gamepad_icons = 1;
    g_left_deadzone = g_right_deadzone = 10;
    g_vsync = true;
    g_fps_limit = kDefaultFpsLimit;
    g_render_backend = kDefaultRenderBackend;
    g_screen_mode = kDefaultScreenMode;
    g_screen_width=1280;g_screen_height=720;
    g_anti_aliasing=g_texture_filtering=g_visual_treatment=-1;
    std::fill(std::begin(g_native_video_details),std::end(g_native_video_details),-1);
    g_native_performance_level=-1;

    char path[512];
    PathNextToModule(kFileName, path, sizeof(path));

    FILE* file = std::fopen(path, "rb");
    if (file == nullptr) {
        WriteTemplate(path);
        return;
    }

    char     line[512];
    unsigned number = 0;
    while (std::fgets(line, sizeof(line), file) != nullptr) {
        ++number;
        ParseLine(line, number);
    }
    std::fclose(file);
}

unsigned WatchCount() { return g_watch_count; }

bool WatchRangeAt(unsigned index, unsigned* low, unsigned* high) {
    if (index >= g_watch_count) {
        return false;
    }
    *low = g_watch[index].lo;
    *high = g_watch[index].hi;
    return true;
}

unsigned ProfileIntervalMs() { return g_profile_ms; }

int CollideWatchDepthMilli() { return g_collide_milli; }

bool StreamTrapEnabled() { return g_strmtrap; }
RenderBackend ConfiguredRenderBackend() { return g_render_backend; }

ScreenMode ConfiguredScreenMode() { return g_screen_mode; }
bool PerfOverlayEnabled() { return g_perf_overlay; }
bool PerfCaptureEnabled() { return g_perf_capture; }
bool PerfFramesEnabled() { return g_perf_frames; }
int ConfiguredComputeWorkers() { return g_compute_workers; }
bool NetworkMenuEnabled() { return g_network_menu; }
GraphicsProfile ConfiguredGraphicsProfile() { return g_graphics_profile; }
unsigned ShadowResolution() { return g_shadow_resolution; }
int ScreenGammaPercent() { return g_video_editing ? g_video_draft.gammaPercent : g_gamma_percent; }
int ScreenBrightnessPercent() { return g_video_editing ? g_video_draft.brightnessPercent : g_brightness_percent; }
bool MotionBlurEnabled() { return g_motion_blur; }
unsigned GamepadIcons() { return g_gamepad_icons; }
unsigned LeftStickDeadzone() { return g_left_deadzone; }
unsigned RightStickDeadzone() { return g_right_deadzone; }
bool VSyncEnabled() { return g_vsync; }
int ConfiguredFpsLimit() { return g_fps_limit; }

namespace {
struct Setting {
    const char* keyword;
    const char* value;
};

bool SaveSettings(const Setting* settings, size_t count) {
    char path[512];
    PathNextToModule(kFileName, path, sizeof(path));
    std::string contents;
    if (FILE* input = std::fopen(path, "rb")) {
        char buffer[1024];
        while (const size_t count = std::fread(buffer, 1, sizeof(buffer), input))
            contents.append(buffer, count);
        const bool failed = std::ferror(input);
        std::fclose(input);
        if (failed) return false;
    } else if (errno != ENOENT) {
        return false;
    }
    std::string updated;
    for (size_t start = 0; start < contents.size();) {
        size_t end = contents.find('\n', start);
        end = end == std::string::npos ? contents.size() : end + 1;
        const std::string line = contents.substr(start, end - start);
        const size_t first = line.find_first_not_of(" \t\r\n");
        bool setting = false;
        for (size_t i = 0; first != std::string::npos && i < count; ++i) {
            const size_t length = std::strlen(settings[i].keyword);
            if (line.compare(first, length, settings[i].keyword) == 0 &&
                (first + length == line.size() || std::strchr(" \t\r\n#", line[first + length]))) {
                setting = true;
                break;
            }
        }
        if (!setting) updated += line;
        start = end;
    }
    if (!updated.empty() && updated.back() != '\n') updated += '\n';
    for (size_t i = 0; i < count; ++i) {
        updated += settings[i].keyword;
        updated += ' ';
        updated += settings[i].value;
        updated += '\n';
    }
    const std::string temporary = std::string(path) + ".tmp";
    FILE* output = std::fopen(temporary.c_str(), "wb");
    if (!output) return false;
    bool ok = std::fwrite(updated.data(), 1, updated.size(), output) == updated.size();
    if (ok) ok = std::fflush(output) == 0;
#ifdef _WIN32
    if (ok) ok = _commit(_fileno(output)) == 0;
#else
    if (ok) ok = fsync(fileno(output)) == 0;
#endif
    if (std::fclose(output) != 0) ok = false;
#ifdef _WIN32
    // Windows rename cannot replace an existing destination.
    if (ok) ok = MoveFileExA(temporary.c_str(), path, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH) != 0;
#else
    if (ok) ok = std::rename(temporary.c_str(), path) == 0;
#endif
    if (!ok) {
        std::remove(temporary.c_str());
        LogError("Could not save settings to %s", path);
        return false;
    }
#ifndef _WIN32
    // A successful rename already publishes the new settings. Keep the
    // running configuration in sync even if directory flushing is unsupported.
    const std::string filename(path);
    const size_t slash = filename.find_last_of('/');
    const std::string directory = slash == std::string::npos ? "." : slash == 0 ? "/" : filename.substr(0, slash);
    const int parent = open(directory.c_str(), O_RDONLY | O_DIRECTORY);
    if (parent >= 0) {
        if (fsync(parent) != 0) LogWarn("Could not synchronize settings directory %s", directory.c_str());
        close(parent);
    }
#endif
    return true;
}

bool SaveSetting(const char* keyword, const char* value) {
    const Setting setting{keyword, value};
    return SaveSettings(&setting, 1);
}
}  // namespace

bool SaveScreenMode(ScreenMode mode) {
    const char* value = ScreenModeName(mode);
    if (!value) return false;
    if (g_video_editing) g_video_draft.screenMode = mode;
    else if (!SaveSetting("screen_mode", value)) return false;
    g_screen_mode = mode;
    return true;
}

bool SavePerfOverlay(bool enabled) {
    if (g_video_editing) g_video_draft.perfOverlay = enabled;
    else if (!SaveSetting("perf_overlay", enabled ? "1" : "0")) return false;
    g_perf_overlay = enabled;
    return true;
}

bool SaveShadowResolution(unsigned resolution) {
    const char* value = resolution == 1024 ? "pc" : resolution == 2048 ? "xbox" : resolution == 4096 ? "ultra" : nullptr;
    if (!value) return false;
    if (g_video_editing) g_video_draft.shadowResolution = resolution;
    else if (!SaveSetting("shadow_resolution", value)) return false;
    g_shadow_resolution = resolution;
    return true;
}
bool SaveGraphicsProfile(GraphicsProfile profile) {
    const char* value = GraphicsProfileName(profile);
    if (!value) return false;
    // Render-resource preparation may reject a preview asynchronously. Publish
    // its fallback to both runtime and draft without persisting any preview.
    if (g_video_editing) g_video_draft.graphicsProfile = profile;
    else if (!SaveSetting("graphics_profile", value)) return false;
    g_graphics_profile = profile;
    return true;
}
bool SaveMotionBlur(bool enabled) {
    if (g_video_editing) g_video_draft.motionBlur = enabled;
    else if (!SaveSetting("motion_blur", enabled ? "1" : "0")) return false;
    g_motion_blur = enabled;
    return true;
}

bool SaveScreenCalibration(int gammaPercent, int brightnessPercent) {
    if (gammaPercent < 50 || gammaPercent > 150 ||
        brightnessPercent < 50 || brightnessPercent > 150) return false;
    if (g_video_editing) {
        g_video_draft.gammaPercent = gammaPercent;
        g_video_draft.brightnessPercent = brightnessPercent;
    } else {
        char gamma[8], brightness[8];
        std::snprintf(gamma, sizeof(gamma), "%d", gammaPercent);
        std::snprintf(brightness, sizeof(brightness), "%d", brightnessPercent);
        const Setting settings[] = {
            {"screen_gamma", gamma}, {"screen_brightness", brightness},
        };
        if (!SaveSettings(settings, 2)) return false;
    }
    g_gamma_percent = gammaPercent;
    g_brightness_percent = brightnessPercent;
    return true;
}

bool SaveGamepadIcons(unsigned style) {
    if (style < 1 || style > 4) return false;
    char value[16]; std::snprintf(value, sizeof(value), "%u", style);
    if (!SaveSetting("gamepad_icons", value)) return false;
    g_gamepad_icons = style;
    return true;
}
bool ResetGamepadOptions() {
    const Setting settings[] = {
        {"gamepad_icons", "1"}, {"left_stick_deadzone", "10"}, {"right_stick_deadzone", "10"},
    };
    if (!SaveSettings(settings, 3)) return false;
    g_gamepad_icons = 1;
    g_left_deadzone = g_right_deadzone = 10;
    return true;
}

bool SaveStickDeadzone(bool right, unsigned percent) {
    if (percent > 50) return false;
    char value[16]; std::snprintf(value, sizeof(value), "%u", percent);
    if (!SaveSetting(right ? "right_stick_deadzone" : "left_stick_deadzone", value)) return false;
    (right ? g_right_deadzone : g_left_deadzone) = percent;
    return true;
}
bool SaveVSync(bool enabled) {
    if (g_video_editing) g_video_draft.vsync = enabled;
    else if (!SaveSetting("vsync", enabled ? "1" : "0")) return false;
    g_vsync = enabled;
    return true;
}
bool SaveFpsLimit(int rate) {
    if (rate != -1 && rate != 0 && (rate < 30 || rate > 1000)) return false;
    char value[16]; std::snprintf(value, sizeof(value), "%d", rate);
    if (g_video_editing) g_video_draft.fpsLimit = rate;
    else if (!SaveSetting("fps_limit", rate == -1 ? "auto" : !rate ? "unlimited" : value)) return false;
    g_fps_limit = rate;
    return true;
}

VideoOptions& EditableVideoOptions() { return g_video_draft; }
unsigned ConfiguredScreenWidth(){return g_screen_width;}
unsigned ConfiguredScreenHeight(){return g_screen_height;}
bool SaveScreenResolution(unsigned width,unsigned height) {
    if(width<320 || width>16384 || height<200 || height>16384)return false;
    char value[32];std::snprintf(value,sizeof(value),"%u %u",width,height);
    if(g_video_editing){g_video_draft.screenWidth=width;g_video_draft.screenHeight=height;}
    else if(!SaveSetting("screen_resolution",value))return false;
    g_screen_width=width;g_screen_height=height;return true;
}

void BeginVideoOptions() {
    if (g_video_editing) return;
    g_video_original = g_video_draft = CurrentVideoOptions();
    g_video_editing = true;
}

bool VideoOptionsChanged() {
    return g_video_editing && g_video_draft != g_video_original;
}

void PreviewVideoOptions() {
    if (g_video_editing && ValidVideoOptions(g_video_draft)) ApplyVideoOptions(g_video_draft);
}

bool AcceptVideoOptions() {
    if (!g_video_editing || !ValidVideoOptions(g_video_draft)) return false;
    char fps[16], gamma[16], brightness[16],aa[8],filtering[8],resolution[32];
    std::snprintf(fps, sizeof(fps), "%d", g_video_draft.fpsLimit);
    std::snprintf(gamma, sizeof(gamma), "%d", g_video_draft.gammaPercent);
    std::snprintf(brightness, sizeof(brightness), "%d", g_video_draft.brightnessPercent);
    const auto& options = g_video_draft;
    std::snprintf(resolution,sizeof(resolution),"%u %u",options.screenWidth,options.screenHeight);
    std::snprintf(aa,sizeof(aa),"%u",options.antiAliasingQuality);
    std::snprintf(filtering,sizeof(filtering),"%u",options.textureFiltering);
    char quality[8],details[8][8];
    std::snprintf(quality,sizeof(quality),"%u",options.levelOfDetail);
    const unsigned values[]{options.worldLod,options.carLod,options.shadowDetail,options.roadReflection,
        options.carReflection,options.carReflectionUpdate,unsigned(options.rain),unsigned(options.overBright)};
    for(unsigned i=0;i<8;++i)std::snprintf(details[i],sizeof(details[i]),"%u",values[i]);
    const Setting settings[] = {
        {"screen_mode", ScreenModeName(options.screenMode)},
        {"screen_resolution",resolution},
        {"graphics_profile", GraphicsProfileName(options.graphicsProfile)},
        {"perf_overlay", options.perfOverlay ? "1" : "0"},
        {"shadow_resolution", options.shadowResolution == 1024 ? "pc" : options.shadowResolution == 2048 ? "xbox" : "ultra"},
        {"motion_blur", options.motionBlur ? "1" : "0"},
        {"vsync", options.vsync ? "1" : "0"},
        {"fps_limit", options.fpsLimit == -1 ? "auto" : options.fpsLimit == 0 ? "unlimited" : fps},
        {"screen_gamma", gamma},
        {"screen_brightness", brightness},
        {"visual_treatment",options.visualTreatment ? "1":"0"},
        {"anti_aliasing",aa},{"texture_filtering",filtering},
        {"quality",quality},{kNativeDetailNames[0],details[0]},{kNativeDetailNames[1],details[1]},
        {kNativeDetailNames[2],details[2]},{kNativeDetailNames[3],details[3]},
        {kNativeDetailNames[4],details[4]},{kNativeDetailNames[5],details[5]},
        {kNativeDetailNames[6],details[6]},{kNativeDetailNames[7],details[7]},
    };
    if (!SaveSettings(settings, sizeof(settings) / sizeof(settings[0]))) return false;
    ApplyVideoOptions(options);
    g_video_original = options;
    g_video_editing = false;
    return true;
}

void CancelVideoOptions() {
    if (!g_video_editing) return;
    ApplyVideoOptions(g_video_original);
    g_video_draft = g_video_original;
    g_video_editing = false;
}

void DefaultVideoOptions() {
    if (!g_video_editing) return;
    g_video_draft = {kDefaultScreenMode, GraphicsProfile::PC, false, 2048,
        true, true, kDefaultFpsLimit, 100, 100};
}
int ConfiguredAntiAliasingQuality(){return g_anti_aliasing;}
int ConfiguredVisualTreatment(){return g_visual_treatment;}
int ConfiguredTextureFiltering(){return g_texture_filtering;}
int ConfiguredNativeVideoDetail(unsigned index){return index<8?g_native_video_details[index]:-1;}
int ConfiguredNativePerformanceLevel(){return g_native_performance_level;}
bool SaveAntiAliasingQuality(unsigned quality) {
    if(quality>3)return false;
    char value[8];std::snprintf(value,sizeof(value),"%u",quality);
    if(g_video_editing)g_video_draft.antiAliasingQuality=quality;
    else if(!SaveSetting("anti_aliasing",value))return false;
    g_anti_aliasing=quality;return true;
}

}  // namespace nfs
