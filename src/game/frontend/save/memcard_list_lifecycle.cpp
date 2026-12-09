#include "game/frontend/language/package_text.h"
#include "game/attrib/profiles/user_profile.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/save/memcard_list_detail.h"

namespace nfs::frontend {
struct MemcardListScreen::Lifetime {
    MemcardListScreen* screen;
    volatile unsigned* setup;
    Credit credit = Credit::None;
};
void MemcardListScreen::ReleaseStage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit == Credit::None) return;
    const auto releaseOne = [](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        if (state.credit == Credit::Files) {
            state.credit = Credit::Base;
            state.screen->files.Destroy();
        } else {
            state.credit = Credit::None;
            state.screen->base.Destroy();
        }
    };
    platform::RunWithRuntimeCleanup(releaseOne,ReleaseStage,payload);
}
void MemcardListScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(reinterpret_cast<void*>(*state.setup));
    const char* const package = Package(screen);
    state.credit = Credit::Base;
    View(screen)->base.table = NFS_AT(rdata_0089E474,0x10);
    screen->files.Initialize(package,reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel)),
        reinterpret_cast<const char*>(NFS_AT(rdata_0089E490)),1,1,0,0);
    const char* const profilePackage = Package(screen);
    View(screen)->refreshCount = 0;
    void* const profile = At<void*>(CurrentRecord(),0x10);
    state.credit = Credit::Files;
    const char* const profileName = attrib::UserProfile::Name(
        reinterpret_cast<const attrib::UserProfile*>(profile));
    FormatPackageText(const_cast<char*>(profilePackage),0xeb406fecu,profileName);
    screen->BuildDisplayRows(*state.setup);
    screen->PublishDeviceChoice();
    screen->BindStartWidget(*state.setup);
    state.credit = Credit::None;
}
MemcardListScreen* MemcardListScreen::Initialize(volatile unsigned& setupWord) {
    Lifetime state{this,&setupWord};
    platform::RunWithRuntimeCleanup(ConstructBody,ReleaseStage,&state);
    return this;
}
void MemcardListScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    View(screen)->base.table = NFS_AT(rdata_0089E474,0x10);
    state.credit = Credit::Base;
    screen->files.Destroy();
    state.credit = Credit::None;
    screen->base.Destroy();
}
void MemcardListScreen::Destroy() {
    Lifetime state{this,nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody,ReleaseStage,&state);
}
MemcardListScreen* MemcardListScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags)&1u)!=0) memory::runtime::Release(this);
    return this;
}
struct MemcardListScreen::Allocation {
    void* const volatile* setup;
    MemcardListScreen* block = nullptr;
    MemcardListScreen* result = nullptr;
    bool armed = false;
};
void MemcardListScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<MemcardListScreen*>(memory::runtime::Allocate(sizeof(MemcardListScreen)));
    state.armed = true;
    if (state.block != nullptr) {
        // The constructor owns a distinct outgoing copy of the factory's setup.
        volatile unsigned setupWord = reinterpret_cast<unsigned>(*state.setup);
        state.result = state.block->Initialize(setupWord);
    }
    void* const owner = At<void*>(CurrentSlots(),0xcc);
    At<MemcardListScreen*>(owner,0x78) = state.result;
    state.armed = false;
}
void MemcardListScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}
MemcardListScreen* MemcardListScreen::Create(void* const volatile& setup) {
    Allocation state{&setup};
    platform::RunWithRuntimeCleanup(AllocateBody,ReleaseAllocation,&state);
    return state.result;
}
} // namespace nfs::frontend
