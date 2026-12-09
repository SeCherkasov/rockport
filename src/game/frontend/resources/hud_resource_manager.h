#pragma once
#include <cstddef>

namespace nfs::file { struct ResourceFile; }
namespace nfs::frontend {

// Process-wide load cells; AdvanceLoad can run with a different receiver.
struct HudResourceLoadState {
    volatile unsigned stage;
    volatile unsigned dragLineHandle;
    file::ResourceFile* volatile minimapRequest;
    volatile int mode;
    const char* volatile screen;

    static HudResourceLoadState& Shared();
    static constexpr int kPendingPackageNameCapacity = 0x20;
    static char* PendingPackageName();

    // The native drag-line resolver writes directly to this cell.
    unsigned* DragLineOutput() { return const_cast<unsigned*>(&dragLineHandle); }
};
static_assert(offsetof(HudResourceLoadState, stage) == 0x00);
static_assert(offsetof(HudResourceLoadState, dragLineHandle) == 0x04);
static_assert(offsetof(HudResourceLoadState, minimapRequest) == 0x08);
static_assert(offsetof(HudResourceLoadState, mode) == 0x0c);
static_assert(offsetof(HudResourceLoadState, screen) == 0x10);
static_assert(sizeof(HudResourceLoadState) == 0x14);

// These are live descriptor cells, including the path chosen for other modes.
struct HudTexturePackages {
    const char* volatile mode2;
    const char* volatile fallback;
    const char* volatile modes3And4;
    const char* volatile modes5And6;

    static const HudTexturePackages& Shared();
    const char* ForMode(int mode) const;
    void ReleaseEntries() const;
};
static_assert(offsetof(HudTexturePackages, mode2) == 0x00);
static_assert(offsetof(HudTexturePackages, fallback) == 0x04);
static_assert(offsetof(HudTexturePackages, modes3And4) == 0x08);
static_assert(offsetof(HudTexturePackages, modes5And6) == 0x0c);
static_assert(sizeof(HudTexturePackages) == 0x10);

// Native manager prefix; the complete allocation size is not established.
struct HudResourceManager {
    enum class State : unsigned { Empty, Loading, Ready, Unloading };
    enum class LoadStage : unsigned { Textures, Minimap, Hud, Complete };
    const void* baseDispatchTable;
    volatile State state;
    file::ResourceFile* volatile request;

    static HudResourceManager& Shared();
    static const char* LayoutFile(unsigned mode);
    bool IsReadyForMode(int mode) const;
    unsigned long long QueryModeArguments(unsigned originalEax, volatile unsigned* incoming) const;
    void Begin(int mode, void* screen);
    unsigned BeginArguments(volatile unsigned* incoming);
    void Unload();
    void AdvanceLoad() __attribute__((noinline));
    static void CompleteResourceFileLoad(unsigned context);
    static void CompleteEntryLoad(void* context);
    void BeginColumnLoad();
    void ApplyColumns();
    static void CompleteHudPackage(void* context);
    static void CompleteHudColumns(void* context);

private:
    void ReleaseResourceFiles();
    void CancelPendingLoads();
    void BeginMinimapLoad();
    void BeginHudLoad();
    void PublishReady();
};
static_assert(offsetof(HudResourceManager, state) == 4);
static_assert(offsetof(HudResourceManager, request) == 8);
}
