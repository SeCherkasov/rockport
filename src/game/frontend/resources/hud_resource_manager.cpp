#include "core/hook.h"
#include "game/world/roads/trackstreamer.h"
#include "game/runtime/exit_registry.h"
#include "game/frontend/map/chopped_minimap_cache.h"
#include "game/frontend/engine/frontend_controller.h"
#include "game/frontend/resources/hud_columns.h"
#include "game/frontend/resources/hud_resource_manager.h"
#include "game/file/archives/resource_file.h"
#include "game/file/bfile_system.h"
#include "game/file/archives/stream_pack_entry_residency.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/file/archives/streamed_texture_bindings.h"
#include "game/world/streaming/track_streaming_completion.h"
#include "game/string/string.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
const char* Empty() { return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)); }

NFS_COPY_REF(rdata_008A04A4);
constexpr const void* kHudBaseDispatchTable =
    rdata_008A04A4_ref + offsetof(copy::Rdata_008A04A4, field_10);
constinit HudResourceManager hudResources{
    kHudBaseDispatchTable, HudResourceManager::State::Empty, nullptr,
};

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit HudResourceLoadState hudResourceLoadState{};
#endif

constinit HudTexturePackages texturePackages{
    copy::rdata_008A8654.field_00,
    copy::rdata_008A863C.field_00,
    copy::rdata_008A8624.field_00,
    copy::rdata_008A8608.field_00,
};
}
// 0x00886570 is in the packed startup table at 0x008EA620.
void RestoreHudResourceManagerBaseTable() {
    HudResourceManager::Shared().baseDispatchTable = kHudBaseDispatchTable;
}

int RegisterHudResourceManagerCleanup() {
    return runtime::ExitRegistry::RegisterAtExit(RestoreHudResourceManagerBaseTable);
}

HudResourceManager& HudResourceManager::Shared() {
    return hudResources;
}
HudResourceLoadState& HudResourceLoadState::Shared() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return hudResourceLoadState;
#else
    return *reinterpret_cast<HudResourceLoadState*>(0x0091cf14u);
#endif
}

char* HudResourceLoadState::PendingPackageName() {
    static constinit char pendingPackageName[kPendingPackageNameCapacity]{};
    return pendingPackageName;
}

const HudTexturePackages& HudTexturePackages::Shared() { return texturePackages; }

const char* HudTexturePackages::ForMode(int mode) const {
    if (mode == 2) return mode2;
    if (mode == 3 || mode == 4) return modes3And4;
    if (mode == 5 || mode == 6) return modes5And6;
    return fallback;
}

static const char* NFS_STDCALL HudTexturePackageNameEntry(int mode) {
    return HudTexturePackages::Shared().ForMode(mode);
}

const char* HudResourceManager::LayoutFile(unsigned mode) {
    switch (mode - 2u) {
    case 0: return reinterpret_cast<const char*>(NFS_AT(rdata_0089FBDC));
    case 1: return reinterpret_cast<const char*>(NFS_AT(rdata_008A05A8));
    case 2: return reinterpret_cast<const char*>(NFS_AT(rdata_008A0598));
    case 3: return reinterpret_cast<const char*>(NFS_AT(rdata_008A0580));
    case 4: return reinterpret_cast<const char*>(NFS_AT(rdata_008A0568));
    default: return reinterpret_cast<const char*>(NFS_AT(rdata_0089FBEC));
    }
}
unsigned long long HudResourceManager::QueryModeArguments(unsigned originalEax, volatile unsigned* incoming) const {
    unsigned reply = originalEax & 0xffffff00u;
    unsigned outgoingEcx = reinterpret_cast<unsigned>(this);
    if (state == State::Ready) {
        const unsigned mode = *incoming;
        const int current = HudResourceLoadState::Shared().mode;
        outgoingEcx = static_cast<unsigned>(current);
        if (mode == 4) reply = current == 3;
        else if (mode == 6) reply = current == 5;
        else reply = (mode & 0xffffff00u) | static_cast<unsigned>(static_cast<unsigned>(current) == mode);
    }
    return (static_cast<unsigned long long>(outgoingEcx) << 32) | reply;
}
bool HudResourceManager::IsReadyForMode(int mode) const {
    volatile unsigned incoming = static_cast<unsigned>(mode);
    return (QueryModeArguments(0, &incoming) & 0xffu) != 0;
}
void HudResourceManager::Begin(int mode, void* screen) {
    volatile unsigned incoming[] = {static_cast<unsigned>(mode), reinterpret_cast<unsigned>(screen)};
    BeginArguments(incoming);
}
unsigned HudResourceManager::BeginArguments(volatile unsigned* incoming) {
    const int mode = static_cast<int>(incoming[0]);
    auto& load = HudResourceLoadState::Shared();
    load.stage = static_cast<unsigned>(LoadStage::Textures);
    const char* const name = HudTexturePackages::Shared().ForMode(mode);
    const unsigned flags = mode == 2 ? 0x2047u : 0x2000u;
    if (mode == 2) {
        const int bytes = file::GetSize(name);
        world::MakeTrackStreamingSpace(&::nfs::world::TrackStreamer::Current(), bytes, 1);
    }
    file::ResourceFile* const created = file::ResourceFile::Create(name, 3, 0, 0, 0);
    request = created;
    // Preserve the accepted port's failed-allocation path.
    if (created == nullptr) { state = State::Empty; return 0; }
    created->SetAllocation(flags, name);
    request->BeginLoad(CompleteResourceFileLoad, reinterpret_cast<unsigned>(this));
    // Native 5A65E0 reads actual S8 after BeginLoad, before publishing state.
    const char* const screen = reinterpret_cast<const char*>(incoming[1]);
    state = State::Loading;
    load.mode = mode;
    load.screen = screen;
    return reinterpret_cast<unsigned>(screen);
}
void HudTexturePackages::ReleaseEntries() const {
    // Each name is read after the previous release callback.
    file::StreamPackEntryResidency::ReleaseTexturePackEntries(mode2);
    file::StreamPackEntryResidency::ReleaseTexturePackEntries(fallback);
    file::StreamPackEntryResidency::ReleaseTexturePackEntries(modes3And4);
    file::StreamPackEntryResidency::ReleaseTexturePackEntries(modes5And6);
}
void HudResourceManager::ReleaseResourceFiles() {
    file::ResourceFile* const textures = request;
    if (textures != nullptr) { file::ResourceFile::Unload(textures); request = nullptr; }
    auto& load = HudResourceLoadState::Shared();
    file::ResourceFile* const minimap = load.minimapRequest;
    if (minimap != nullptr) { file::ResourceFile::Unload(minimap); load.minimapRequest = nullptr; }
}
void HudResourceManager::CancelPendingLoads() {
    auto& load = HudResourceLoadState::Shared();
    char* const pending = HudResourceLoadState::PendingPackageName();
    if (str::Compare(pending, Empty()) == 0) {
        unsigned handle = load.dragLineHandle;
        if (handle != 0) {
            ::nfs::file::StreamPackEntryResidency::ReleaseTextureReferences(&handle, 1);
            load.dragLineHandle = 0;
        }
    } else {
        HudColumnResources::Shared().ReleaseHandles();
        file::StreamPackLifetime::ReleaseTexture(pending);
        str::Format(pending, Empty());
    }
}
void HudResourceManager::Unload() {
    file::StreamedTextureBindings::WaitForPack(nullptr);
    state = State::Unloading;
    FEController::Current()->NotifyPackagesChanged();
    HudTexturePackages::Shared().ReleaseEntries();
    ReleaseResourceFiles();
    ChoppedMinimapCache* const minimap = ChoppedMinimapCache::Shared();
    if (minimap != nullptr) minimap->Reconcile(nullptr, 0);
    CancelPendingLoads();
    request = nullptr;
    state = State::Empty;
    HudResourceLoadState::Shared().screen = nullptr;
}
}

NFS_BIND_CODE(0x005694a0, nfs::frontend::HudTexturePackageNameEntry);
NFS_DIAGNOSTIC_CODE(0x005694a0, nfs::frontend::HudTexturePackageNameEntry);
NFS_BIND_CODE(0x00886570, nfs::frontend::RegisterHudResourceManagerCleanup);
NFS_DIAGNOSTIC_CODE(0x00886570, nfs::frontend::RegisterHudResourceManagerCleanup);
NFS_BIND_CODE(0x0088e4c0, nfs::frontend::RestoreHudResourceManagerBaseTable);
NFS_DIAGNOSTIC_CODE(0x0088e4c0, nfs::frontend::RestoreHudResourceManagerBaseTable);
