#include "game/frontend/map/chopped_minimap_cache.h"
#include "game/frontend/engine/frontend_controller.h"
#include "game/frontend/resources/hud_resource_manager.h"
#include "game/frontend/resources/hud_customization.h"
#include "game/frontend/resources/hud_layout_resources.h"
#include "game/file/archives/resource_file.h"
#include "game/file/archives/stream_entry_requests.h"
#include "game/file/archives/stream_pack_lifetime.h"
#include "game/string/string.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <cstdlib>

namespace nfs::frontend {
void SetField24_515b90(void*, unsigned);
void SetField8c_514fb0(void*, unsigned);
void* SelectByName(const char*, const void*);
void* SelectNodeOfKind1_5251a0(const char*, const void*);

void HudResourceManager::CompleteResourceFileLoad(unsigned context) {
    reinterpret_cast<HudResourceManager*>(context)->AdvanceLoad();
}

void HudResourceManager::CompleteEntryLoad(void* context) {
    static_cast<HudResourceManager*>(context)->AdvanceLoad();
}

void HudResourceManager::AdvanceLoad() {
    // The counter is process-shared in the image, even for a non-shared receiver.
    auto& load = HudResourceLoadState::Shared();
    const unsigned next = load.stage + 1u;
    load.stage = next;
    switch (static_cast<LoadStage>(next)) {
    case LoadStage::Minimap: BeginMinimapLoad(); break;
    case LoadStage::Hud: BeginHudLoad(); break;
    case LoadStage::Complete: PublishReady(); break;
    default: break;
    }
}
void HudResourceManager::BeginMinimapLoad() {
    auto& load = HudResourceLoadState::Shared();
    char path[0x40], name[0x20];
    const char* const empty = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    str::Format(path, empty);
    str::Format(name, empty);
    if (!HudLayoutResources::HasMinimapPackage(load.mode, {name, 0x20}, {path, 0x40})) {
        AdvanceLoad();
        return;
    }
    ChoppedMinimapCache::Shared()->SetTextureStem(name);
    // 661760 creates and starts the file before returning it for publication.
    auto* const minimap = file::ResourceFile::Create(path, 4, 0, 0, 0);
    minimap->BeginLoad(nullptr, 0);
    load.minimapRequest = minimap;
    unsigned handle = str::Hash(name);
    file::StreamEntryRequests::LoadTextures(&handle, 1, CompleteEntryLoad, this, 0);
}
void HudResourceManager::BeginHudLoad() {
    auto& load = HudResourceLoadState::Shared();
    char* const pending = HudResourceLoadState::PendingPackageName();
    const bool named = HudCustomization::WritePath(load.mode, pending);
    // The resolver writes float bits which are held before the node lookup.
    float line = 0.0f;
    HudLayoutResources::ResolveDragLine(load.mode, load.DragLineOutput(), &line);
    unsigned lineBits;
    __builtin_memcpy(&lineBits, &line, sizeof(lineBits));
    __asm__ volatile("" : "+r"(lineBits) : : "memory");
    void* const lineNode = SelectByName(load.screen, reinterpret_cast<const void*>(0xcdfce1b0u));
    SetField8c_514fb0(lineNode, lineBits);
    if (named) {
        // Preserve the accepted failure policy: no callback means no continuation.
        if (file::StreamPackLifetime::AcquireTexture(pending, CompleteHudPackage, this, 0) == 0)
            std::abort();
        return;
    }
    const unsigned held = load.dragLineHandle;
    const char* const screen = load.screen;
    void* const node = SelectNodeOfKind1_5251a0(screen, reinterpret_cast<const void*>(0x309878bcu));
    SetField24_515b90(node, held);
    unsigned handle = load.dragLineHandle;
    file::StreamEntryRequests::LoadTextures(&handle, 1, CompleteEntryLoad, this, 0);
}
void HudResourceManager::PublishReady() {
    // Native 5A08DB holds this notifier before publishing shared state2.
    FEController* const notifier = FEController::Current();
    Shared().state = State::Ready;
    notifier->NotifyPackagesChanged();
    audio::SoundChannelFlags::Apply(0, 0xc, reinterpret_cast<void*>(NFS_AT(rdata_008A252C)));
}
}
