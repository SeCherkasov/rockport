#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/input/joy_input.h"
#include "game/frontend/loading/events.h"
#include "game/message/events/original_event_tables.h"
#include "game/frontend/screens/screen_stack.h"
#include "game/audio/nis/sound_channel_flags.h"
#include "game/frontend/input/action_queue_channels.h"
#include "game/frontend/manager/manager.h"
#include "game/runtime/flow/manager.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include <new>

namespace nfs::file { void RaiseGlobal_64a7a0(int); }
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void*, const char*);
bool CurrentChildHasKey_524a10(const char*, const void*, const void*);
void SelectChildByKey_524920(const char*, const void*, const void*, char);
namespace {
struct ChannelEvent {
    message::QueuedEvent base;
    unsigned channel;
    unsigned char enabled;
    unsigned char unk_0d[3];
};
static_assert(sizeof(ChannelEvent) == 16);
struct Creation {
    FadeScreenEvent* event;
    unsigned char kind;
    volatile bool armed = false;
    volatile bool completed = false;
};
void BuildFade(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    auto* const event = state.event;
    const char* const package = reinterpret_cast<const char*>(NFS_AT(rdata_00897404));
    event->base.bytes = 0x10;
    state.armed = true;
    event->base.vtable = NFS_AT(rdata_008A7A9C, 0x20);
    event->kind = state.kind;
    file::RaiseGlobal_64a7a0(2);
    if (!NameExists_516b50(*OpaqueAt<void*>(NFS_AT(publishedFrontendController)), package)) {
        ScreenPackageStack::Current()->PushUncontrolledPackage(package, 0x67);
    }
    if (game::GameFlowManager::Current().State() == 3 &&
        ActionQueueChannels::IsEnabled(
            reinterpret_cast<ActionQueueChannels*>(*OpaqueAt<JoyInput*>(NFS_ADDR(CurrentJoyInputSlot()))), 4)) {
        ActionQueueChannels::Reset(
            reinterpret_cast<ActionQueueChannels*>(*OpaqueAt<JoyInput*>(NFS_ADDR(CurrentJoyInputSlot()))), 4, 1);
    }
    FEManager::Current()->controllerPromptsBlocked = 1;
    const void* const object = reinterpret_cast<const void*>(0x027ff2dc);
    const void* const normalScript = reinterpret_cast<const void*>(0x5079c8f8);
    if (!CurrentChildHasKey_524a10(package, object, normalScript)) {
        SelectChildByKey_524920(package, object,
            event->kind != 0 ? reinterpret_cast<const void*>(0xd42290dd) : normalScript, 1);
    }
    void* const slot = message::EventArena::Allocate(0x10);
    if (slot != nullptr) {
        auto* channel = ::new (slot) ChannelEvent;
        channel->base.bytes = 0x10;
        channel->base.vtable = NFS_AT(rdata_008A7584, 0xc);
        channel->channel = 0xb;
        channel->enabled = 1;
    }
    audio::SoundChannelFlags::Apply(1, 0xe,
        reinterpret_cast<void*>(NFS_AT(rdata_008A6C4C)));
    state.completed = true;
}
void RetireFailure(void* payload) {
    auto& state = *static_cast<Creation*>(payload);
    // 62c9a0 state 0 / 877b00 only resets the event base table.
    if (state.armed && !state.completed) state.event->base.ResetBase();
}
}
FadeScreenEvent* FadeScreenEvent::Construct(void* storage, unsigned char kind) {
    auto* event = ::new (storage) FadeScreenEvent;
    Creation state{event, kind};
    platform::RunWithRuntimeCleanup(BuildFade, RetireFailure, &state);
    return event;
}
}  // namespace nfs::frontend

namespace nfs::message {
void* NFS_THISCALL FadeScreenOn_62c9a0(void* storage, unsigned char kind) {
    return frontend::FadeScreenEvent::Construct(storage, kind);
}
}
NFS_BIND_CODE(0x0062c9a0, nfs::message::FadeScreenOn_62c9a0);
NFS_DIAGNOSTIC_CODE(0x0062c9a0, nfs::message::FadeScreenOn_62c9a0);
