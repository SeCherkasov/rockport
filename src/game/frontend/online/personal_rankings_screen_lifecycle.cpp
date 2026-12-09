#include "core/original_data/shared/text_tokens.h"
#include "game/frontend/language/package_text.h"
#include "game/net/accounts/persona_record_cache.h"
#include "game/frontend/online/selected_identity_storage.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/online/personal_rankings_screen_detail.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace personal_rankings_detail;
struct OnlinePersonalRankingsScreen::Construction {
    OnlinePersonalRankingsScreen* screen;
    void* setup;
    volatile bool baseInitialized = false;
};
void OnlinePersonalRankingsScreen::ReleaseBase(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    if (state.baseInitialized) {
        state.baseInitialized = false;
        state.screen->base.Destroy();
    }
}
void OnlinePersonalRankingsScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Construction*>(payload);
    auto* const screen = state.screen;
    auto* const fields = static_cast<volatile OnlinePersonalRankingsScreen*>(screen);
    screen->base.Initialize(state.setup);
    state.baseInitialized = true;
    fields->base.table = NFS_AT(rdata_0089E8E4, 0x24);
    fields->waitDialog = nullptr;
    fields->requestCompleted = 0;
    fields->category = 0;
    net::Construct_51a2f0(screen->rankingsStorage);
    fields->unk_270 = 0;
    fields->slotBase = 3;
    fields->requestSlot = 0xffffffffu;
    fields->requestStatus = 0xffffffffu;
    fields->rankingKind = 0;
    auto* const manager = FEManager::Current();
    manager->allowControllerPromptsDuringSimulation = 0;
    net::PersonaRecordCache::Reset(
        static_cast<net::PersonaRecordCache::Storage*>(sweep13::GetSingleton_796d30()));
    fields->categoryKeys[0] = 0x034fa2c1u;
    fields->categoryKeys[1] = 0xb94fd70eu;
    fields->categoryKeys[2] = 0x6f547e4cu;
    screen->PublishTitle();
    screen->RequestRanks();
    state.baseInitialized = false;
}
void OnlinePersonalRankingsScreen::PublishTitle() {
    const auto* const fields = static_cast<const volatile OnlinePersonalRankingsScreen*>(this);
    const char* const format = reinterpret_cast<const char*>(NFS_AT(singleStringFormat));
    if (!IsOverlay()) {
        void* const settings = Global<void*>(NFS_AT(bss_0091CF90));
        const char* const package = fields->base.packageName;
        const void* const name = ::nfs::frontend::SelectedIdentityStorage(
            static_cast<unsigned char*>(settings) + 0x134);
        FormatPackageText(const_cast<char*>(package), 0x7326e44cu, format,
                      static_cast<const char*>(name));
    } else {
        FormatPackageText(const_cast<char*>(fields->base.packageName), 0x7326e44cu,
                      format, reinterpret_cast<const char*>(NFS_AT(data_008F3300, 0x10)));
    }
}
OnlinePersonalRankingsScreen* OnlinePersonalRankingsScreen::Initialize(void* setup) {
    Construction state{this, setup};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseBase, &state);
    return this;
}
void OnlinePersonalRankingsScreen::Destroy() {
    PersonalRankingsRequest::Destroy(this);
}
OnlinePersonalRankingsScreen* OnlinePersonalRankingsScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        memory::runtime::Release(this);
    return this;
}
struct OnlinePersonalRankingsScreen::Allocation {
    void* const volatile* setup;
    OnlinePersonalRankingsScreen* block = nullptr;
    OnlinePersonalRankingsScreen* result = nullptr;
    bool armed = false;
};
void OnlinePersonalRankingsScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<OnlinePersonalRankingsScreen*>(memory::runtime::Allocate(sizeof(OnlinePersonalRankingsScreen)));
    state.armed = true;
    if (state.block != nullptr) state.result = state.block->Initialize(*state.setup);
    state.armed = false;
}
void OnlinePersonalRankingsScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (state.armed) {
        state.armed = false;
        // Existing placement-failure boundary: block, class descriptor, zero.
        ::nfs::memory::runtime::Release(state.block);
    }
}
OnlinePersonalRankingsScreen* OnlinePersonalRankingsScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend
