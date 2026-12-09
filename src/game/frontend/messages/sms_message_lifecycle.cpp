#include "game/memory/runtime_memory.h"
#include "game/frontend/messages/sms_message_detail.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "platform/runtime_cleanup.h"

namespace nfs::frontend {
using namespace sms_message_detail;
struct SMSMessageScreen::Lifetime {
    SMSMessageScreen* screen;
    void* setup;
    void* volatile* setupCell;
    Credit credit = Credit::None;
};
void SMSMessageScreen::ReleaseStage(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.credit == Credit::None) return;
    const auto releaseOne = [](void* payload) {
        auto& state = *static_cast<Lifetime*>(payload);
        if (state.credit == Credit::Text) {
            state.credit = Credit::Base;
            state.screen->text.Destroy();
        } else {
            state.credit = Credit::None;
            state.screen->base.Destroy();
        }
    };
    platform::RunWithRuntimeCleanup(releaseOne, ReleaseStage, payload);
}
void SMSMessageScreen::PublishSoundState(void* volatile& allocationCell, unsigned enabled) {
    struct Event {
        void* volatile* cell;
        unsigned enabled;
        bool armed = false;
    } state{&allocationCell, enabled};
    const auto construct = [](void* payload) {
        auto& state = *static_cast<Event*>(payload);
        void* const block = memory::BumpAllocate(0x10);
        *state.cell = block;
        state.armed = true;
        if (block != nullptr) audio::Construct_6253d0(block, Pointer(0xd), state.enabled);
        state.armed = false;
    };
    const auto release = [](void* payload) {
        auto& state = *static_cast<Event*>(payload);
        if (!state.armed) return;
        state.armed = false;
        // Native placement cleanup reads the allocation cell afresh.
        CodeAt<void(void*, unsigned)>(0x00627420u)(*state.cell, 0x10);
    };
    platform::RunWithRuntimeCleanup(construct, release, &state);
}
void SMSMessageScreen::ConfigureSound(unsigned enabled) {
    audio::SoundChannelFlags::Apply(static_cast<unsigned char>(enabled == 0), 4,
        enabled ? Pointer(NFS_AT(rdata_0089EBC0)) : Pointer(NFS_AT(rdata_0089B1FC)));
    audio::SoundChannelFlags::Apply(static_cast<unsigned char>(enabled), 5,
        Pointer(NFS_AT(rdata_0089B1F0, 4)));
}
void SMSMessageScreen::ConstructBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    screen->base.Initialize(state.setup);
    state.credit = Credit::Base;
    View(screen)->base.table = NFS_AT(rdata_0089B208);
    screen->text.Initialize();
    void* const package = At<void*>(state.setup, 0);
    state.credit = Credit::Text;
    screen->scrollBar.Initialize(package, reinterpret_cast<const char*>(NFS_AT(rdata_0089E960)), 1, 1, 0);
    View(screen)->message = At<SMSMessageRecord*>(state.setup, 8);
    // 55387f reuses the original setup formal after the held setup has served its reads.
    PublishSoundState(*state.setupCell, 1);
    screen->ConfigureSound(1);
    screen->RefreshText();
    state.credit = Credit::None;
}
SMSMessageScreen* SMSMessageScreen::Initialize(void* volatile& setupCell) {
    Lifetime state{this, setupCell, &setupCell};
    platform::RunWithRuntimeCleanup(ConstructBody, ReleaseStage, &state);
    return this;
}
void SMSMessageScreen::DestroyBody(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto* const screen = state.screen;
    View(screen)->base.table = NFS_AT(rdata_0089B208);
    state.credit = Credit::Text;
    void* volatile event = nullptr;
    PublishSoundState(event, 0);
    screen->ConfigureSound(0);
    state.credit = Credit::Base;
    screen->text.Destroy();
    state.credit = Credit::None;
    screen->base.Destroy();
}
void SMSMessageScreen::Destroy() {
    Lifetime state{this, nullptr, nullptr};
    platform::RunWithRuntimeCleanup(DestroyBody, ReleaseStage, &state);
}
SMSMessageScreen* SMSMessageScreen::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) memory::runtime::Release(this);
    return this;
}
struct SMSMessageScreen::Allocation {
    void* const volatile* setup;
    SMSMessageScreen* block = nullptr;
    SMSMessageScreen* result = nullptr;
    bool armed = false;
};
void SMSMessageScreen::AllocateBody(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    state.block = static_cast<SMSMessageScreen*>(memory::runtime::Allocate(sizeof(SMSMessageScreen)));
    state.armed = true;
    if (state.block != nullptr) state.result = sms_message_entries::Initialize(state.block, *state.setup);
    state.armed = false;
}
void SMSMessageScreen::ReleaseAllocation(void* payload) {
    auto& state = *static_cast<Allocation*>(payload);
    if (!state.armed) return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.block);
}
SMSMessageScreen* SMSMessageScreen::Create(void* const volatile& setupCell) {
    Allocation state{&setupCell};
    platform::RunWithRuntimeCleanup(AllocateBody, ReleaseAllocation, &state);
    return state.result;
}
} // namespace nfs::frontend
