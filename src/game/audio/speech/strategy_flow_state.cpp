#include "game/audio/speech/speech_strategyflow.h"
#include "game/audio/speech/speech_speechflow.h"
#include "core/hook.h"

namespace nfs::audio {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using ActionFn = void NFS_THISCALL(void* self);
using ChangeStateFn = void NFS_THISCALL(void* self, int state);
} // namespace

// 704800: void thiscall0/RET0. -1 is idle; unknown states transition to 0.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL Speech_StrategyFlow::Update(void* self) {
    const int state = static_cast<Speech_SpeechFlow*>(self)->currentState;
    if (state == -1) {
        return;
    }
    const unsigned offset = DispatchSlotForState(state);
    if (offset == 0u) {
        Slot<ChangeStateFn>(self, 0xc)(self, 0);
        return;
    }
    Slot<ActionFn>(self, offset)(self);
}

// Offsets are the established strategy vtable actions, not new state identities.
unsigned Speech_StrategyFlow::DispatchSlotForState(int state) {
    switch (state) {
    case 0: return 0x24;
    case 1: return 0x28;
    case 2: return 0x38;
    case 3: return 0x3c;
    case 4: return 0x40;
    case 5: return 0x44;
    case 0x14d: return 0x2c;
    case 999: return 0x30;
    case 1000: return 0x34;
    default: return 0u;
    }
}

// 700920: boolAL thiscall0/RET0; physical upperEAX is not part of this reply.
bool NFS_THISCALL Speech_StrategyFlow::IsTransitionable(void* self) {
    const unsigned state = static_cast<Speech_SpeechFlow*>(self)->currentState;
    return state == static_cast<unsigned>(-1) || state == 0x14du;
}

// 7008C0: both callbacks use fresh vptr reads before the late +0C clear.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL Speech_StrategyFlow::Reset(void* self) {
    Slot<ActionFn>(self, 0x30)(self);
    Slot<ChangeStateFn>(self, 0xc)(self, -1);
    static_cast<Speech_SpeechFlow*>(self)->field_c = 0u;
}

// 7008E0: keep the original pre-callback clear and post-callback store order.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL Speech_StrategyFlow::Terminal(void* self) {
    auto* const flow = static_cast<Speech_StrategyFlow*>(self);
    flow->field_c = 0u;
    Slot<ChangeStateFn>(self, 0xc)(self, -1);
    At<unsigned>(self, 0x18) = 0u;
    At<unsigned>(self, 0x14) = 0u;
    At<unsigned>(self, 0x20) = 0u;
    At<unsigned>(self, 0x1c) = 0u;
    flow->field_24 = 0u;
    flow->field_28 = 0u;
    flow->field_30 = 0;
    flow->field_2c = 0u;
    At<unsigned>(self, 0x10) = 0u;
    flow->field_34 = 0;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x00704800, nfs::audio::Speech_StrategyFlow::Update);
NFS_DIAGNOSTIC_CODE(0x00704800, nfs::audio::Speech_StrategyFlow::Update);
NFS_BIND_CODE(0x00700920, nfs::audio::Speech_StrategyFlow::IsTransitionable);
NFS_DIAGNOSTIC_CODE(0x00700920, nfs::audio::Speech_StrategyFlow::IsTransitionable);
NFS_BIND_CODE(0x007008c0, nfs::audio::Speech_StrategyFlow::Reset);
NFS_DIAGNOSTIC_CODE(0x007008c0, nfs::audio::Speech_StrategyFlow::Reset);
NFS_BIND_CODE(0x007008e0, nfs::audio::Speech_StrategyFlow::Terminal);
NFS_DIAGNOSTIC_CODE(0x007008e0, nfs::audio::Speech_StrategyFlow::Terminal);
