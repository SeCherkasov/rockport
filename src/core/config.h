#pragma once

#include "core/paths.h"

// Startup settings and diagnostics, read from rockport.cfg next to the
// executable. Renderer selection is a startup setting; diagnostic rules only
// watch and write to the log, and are disabled unless requested.
//
// Syntax, one rule per line, # starts a comment:
//
//     renderer vulkan           vulkan or opengl
//     watch 0x9384b0-0x93862f   report every write into that range
//     profile 5                 sample where the main thread is, every 5 ms
//     collide 0                 log every world contact the collider accepts
//     strmtrap                  check every stream handle Advance is given
//
// `watch` puts the pages holding the range under read-only protection and
// turns every write that lands inside it into a line in the log naming the
// instruction that did it. It exists for the crash that leaves no trail -- a
// stray write into the game's .data, found only much later when something
// reads what was overwritten -- where a bisect costs a dozen runs and this
// costs one. Every write to the same pages, in range or not, then goes
// through two exceptions, so the game runs slower while it is armed.
//
// The file is edited by whoever is testing the game, on a machine where a
// rebuild is not available; that is why it exists at all.

// The file name, so that the log can name it without a second spelling.
#define NFS_CONFIG_NAME NFS_FILE_STEM ".cfg"

namespace nfs {

enum class RenderBackend { Vulkan, OpenGL, Invalid };
RenderBackend ConfiguredRenderBackend();

// Saved request; rendering publishes the prepared profile at a frame boundary.
enum class GraphicsProfile { PC, Xbox360, Enhanced };
GraphicsProfile ConfiguredGraphicsProfile();
bool SaveGraphicsProfile(GraphicsProfile profile);

enum class ScreenMode { Fullscreen, Borderless, Windowed };
ScreenMode ConfiguredScreenMode();
unsigned ConfiguredScreenWidth();
unsigned ConfiguredScreenHeight();
// Runtime fallback updates the active draft too, preserving cancel semantics.
bool SaveScreenResolution(unsigned width, unsigned height);
// Optional compact frame/process/GPU statistics panel; disabled by default.
bool PerfOverlayEnabled();
bool PerfCaptureEnabled();
// Bounded successful-present samples; dumped at shutdown, disabled by default.
bool PerfFramesEnabled();
// Startup compute workers: -1 uses the affinity budget, 0 runs on group owners.
// The pool clamps explicit 0..7 requests to that budget on first construction.
int ConfiguredComputeWorkers();
// Show both stock LAN Game and Online main-menu entries; disabled by default.
bool NetworkMenuEnabled();
// Save and apply immediately, preserving unrelated config settings.
bool SavePerfOverlay(bool enabled);
// Port graphics menu settings; fixed shadow/effect corrections have no switches.
unsigned ShadowResolution();
bool MotionBlurEnabled();
// Display correction percentages, 50..150; 100 preserves the profile's output.
// During editing these follow the draft immediately for live calibration.
int ScreenGammaPercent();
int ScreenBrightnessPercent();
bool SaveScreenCalibration(int gammaPercent, int brightnessPercent);
bool SaveShadowResolution(unsigned resolution);
bool SaveMotionBlur(bool enabled);
// Controller icon style: 1 Xbox, 2 PlayStation, 3 stock, 4 Nintendo Switch.
unsigned GamepadIcons();
unsigned LeftStickDeadzone();
unsigned RightStickDeadzone();
bool VSyncEnabled();
// -1 follows the active monitor, 0 is unlimited, positive values are FPS.
int ConfiguredFpsLimit();
bool SaveGamepadIcons(unsigned style);
bool ResetGamepadOptions();
bool SaveStickDeadzone(bool right, unsigned percent);
bool SaveVSync(bool enabled);
bool SaveFpsLimit(int rate);
// Preserve other settings and comments when saving the menu selection.
bool SaveScreenMode(ScreenMode mode);

struct VideoOptions {
    ScreenMode screenMode;
    GraphicsProfile graphicsProfile;
    bool perfOverlay;
    unsigned shadowResolution;
    bool motionBlur;
    bool vsync;
    int fpsLimit;
    int gammaPercent;
    int brightnessPercent;
    unsigned antiAliasingQuality=0,textureFiltering=0;
    bool visualTreatment=true;
    unsigned screenWidth=1280,screenHeight=720;
    unsigned levelOfDetail=5,worldLod=2,carLod=1,shadowDetail=2;
    unsigned roadReflection=2,carReflection=1,carReflectionUpdate=1;
    bool rain=true,overBright=true;
    bool operator==(const VideoOptions&) const = default;
};
// One edit session spans Video and Advanced. Preview changes runtime only;
// accept writes the complete valid selection atomically. A failed accept keeps
// the edit session open. Cancel restores its original runtime values.
VideoOptions& EditableVideoOptions();
void BeginVideoOptions();
bool VideoOptionsChanged();
void PreviewVideoOptions();
bool AcceptVideoOptions();
void CancelVideoOptions();
// Reset the shared draft; the caller chooses when to preview or accept it.
void DefaultVideoOptions();
// -1 retains the imported PC registry setting until Video adopts a draft.
int ConfiguredAntiAliasingQuality();
int ConfiguredTextureFiltering();
int ConfiguredVisualTreatment();
// NativeVideoDetail indices retain the original display fields' meanings.
int ConfiguredNativeVideoDetail(unsigned index);
int ConfiguredNativePerformanceLevel();
bool SaveAntiAliasingQuality(unsigned quality);

// Reads the file. Missing or empty selects Vulkan and arms no diagnostics.
void LoadConfig();

// The watch ranges, in the order they were read. Both bounds are inclusive.
unsigned WatchCount();
bool WatchRangeAt(unsigned index, unsigned* low, unsigned* high);

// How often, in milliseconds, to sample where the main thread is; zero means
// not at all, which is the default.
//
//     profile 5
//
// A drop in frame rate does not halve: every set of bodies in between runs
// somewhere in between too, so bisecting asks a question whose answer is a
// matter of opinion. Sampling asks a different one -- which of our bodies the
// frame time is actually spent in -- and answers it in one run.
unsigned ProfileIntervalMs();

// Whether to log world contacts, and from what depth upward; -1 means not at
// all, which is the default.
//
//     collide 0     every contact
//     collide 60    only contacts at least 0.060 deep
//
// This exists for the defect that cannot be asked to happen: the car strikes
// something that is not drawn, rarely and not on demand. A contact that the
// collider accepted is a fact, and it is written with the point, the normal,
// the depth and the whole contact record, so that the run that finally
// catches it leaves the evidence behind instead of an impression.
int CollideWatchDepthMilli();

// Whether to arm the trap of platform/win32/strmtrap.h, which checks every
// stream handle 0x004B3030 is given against the buffers 0x004B2BA0 laid out
// and 0x007F7F1E freed. Off by default.
//
//     strmtrap
bool StreamTrapEnabled();

}  // namespace nfs
