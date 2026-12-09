#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/frontend/screens/uieatraxscreen.h"
#include "core/fill.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
namespace {
struct Lifetime {
    UIEATraxScreen* screen;
    void* setup;
    volatile int stage = -1;
};
void ReleaseRemaining(void*);
void ReleaseOne(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    const int stage = state.stage;
    state.stage = stage - 1;
    if (stage == 1) state.screen->tracks.Destroy();
    else if (stage == 0) state.screen->base.Destroy();
}
void ReleaseRemaining(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseOne, ReleaseRemaining, payload);
}
}
EATraxSettings* UIEATraxScreen::CurrentSettings() {
    void* const database = *reinterpret_cast<void* volatile*>(NFS_AT(bss_0091CF90));
    return *reinterpret_cast<EATraxSettings* volatile*>(static_cast<unsigned char*>(database) + 0x10);
}
EATraxSong* UIEATraxScreen::Song(unsigned track) {
    auto* const pool = attrib::detail::licensedMusicStorage.first;
    return *reinterpret_cast<EATraxSong* volatile*>(pool + track);
}
void UIEATraxScreen::BindHeader() {
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    void* object = nullptr;
    const char* const name = fields->base.packageName;
    if (name != nullptr) {
        void* const registry = *reinterpret_cast<void* volatile*>(NFS_AT(publishedFrontendController));
        void* const package = ScreenPackageStack::FindPackage(
            static_cast<const ScreenPackageStack*>(registry), name);
        if (package != nullptr) {
            void* const found = static_cast<FEPackage*>(package)->FindObjectByHash(0xca74a2fau);
            if (found != nullptr && *reinterpret_cast<volatile int*>(static_cast<unsigned char*>(found) + 0x18) == 2)
                object = found;
        }
    }
    fields->header = object;
}
void UIEATraxScreen::CaptureOriginals() {
    auto* const fields = static_cast<volatile UIEATraxScreen*>(this);
    const unsigned bytes = static_cast<unsigned>(fields->trackCount) << 3;
    auto* const source = CurrentSettings();
    void* const block = ::nfs::memory::runtime::Allocate(bytes);
    // 55A458 reads the copy count after allocation, before publishing the block.
    const unsigned copyBytes = static_cast<unsigned>(fields->trackCount) << 3;
    fields->originalPlaylist = static_cast<EATraxPlaylistRecord*>(block);
    CopyBlock(block, source->playlist, copyBytes);
    fields->originalPlaybackOrder = static_cast<volatile EATraxSettings*>(CurrentSettings())->playbackOrder;
}
UIEATraxScreen* UIEATraxScreen::Initialize(void* setup) {
    Lifetime state{this, setup};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const screen = state.screen;
        auto* const fields = static_cast<volatile UIEATraxScreen*>(screen);
        screen->base.Initialize(state.setup);
        const char* const name = fields->base.packageName;
        state.stage = 0;
        fields->base.table = NFS_AT(rdata_0089D344, 0x18);
        screen->tracks.Initialize(name,
            reinterpret_cast<const char*>(NFS_AT(rdata_0089EE24)),
            reinterpret_cast<const char*>(NFS_AT(rdata_0089E8AC)), 1, 1, 0, 1);
        fields->visibleRows = 4;
        const unsigned begin = reinterpret_cast<unsigned>(attrib::detail::licensedMusicStorage.first);
        // 55A3D0 precedes the slider credit at 55A3D8.
        asm volatile("" : : "r"(begin) : "memory");
        state.stage = 1;
        fields->trackCount = begin == 0 ? 0 :
            static_cast<int>(reinterpret_cast<unsigned>(attrib::detail::licensedMusicStorage.last) - begin) >> 2;
        fields->reordering = 0;
        fields->tracks.unk_ac = 1;
        fields->tracks.inputMessage = 1;
        screen->BindHeader();
        screen->CaptureOriginals();
        screen->BuildRows();
        state.stage = -1;
    }, ReleaseRemaining, &state);
    return this;
}
void UIEATraxScreen::Destroy() {
    Lifetime state{this, nullptr};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        auto* const screen = state.screen;
        auto* const fields = static_cast<volatile UIEATraxScreen*>(screen);
        fields->base.table = NFS_AT(rdata_0089D344, 0x18);
        void* const snapshot = fields->originalPlaylist;
        // Dtor map 8D1338 credits only base, even when free or slider throws.
        state.stage = 0;
        ::nfs::memory::runtime::Release(snapshot);
        screen->tracks.Destroy();
        state.stage = -1;
        screen->base.Destroy();
    }, ReleaseRemaining, &state);
}
}  // namespace nfs::frontend
