#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/memory/scalar_deleting_storage.h"
#include "game/audio/speech/speech_speechflow.h"
#include "game/message/events/hermes_handler.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { long double RandomScaled(float scale); }
namespace nfs::sweep03 { bool NFS_THISCALL RangeCheck1A4_1A8(void* self); }
namespace nfs::sweepK { unsigned NFS_THISCALL EmitDispPursuitEscalation_7171e0(void* self); }
namespace nfs::nis { unsigned NFS_THISCALL Sink_717190(void* self); }

namespace nfs::audio {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
} // namespace

// 71E370: native4 full-pointer thiscall0/RET0.
// Original state0 starts before own-vptr/choice/subscription. On unwind only,
// 880330 -> 7006A0 restores the base vptr; a completed constructor retains its own.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL PursuitSpeechFlow::Construct(void* self) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    At<unsigned>(base, 0x4) = 0u;
    At<int>(base, 0x8) = -1;
    At<unsigned>(base, 0xc) = 0u;
    At<unsigned>(base, 0x14) = 0u;
    At<unsigned char>(base, 0x18) = 0;
    At<unsigned char>(base, 0x19) = 0;
    At<unsigned short>(base, 0x1a) = 0;
    struct Construction {
        void* self;
        bool complete;
    } construction{self, false};
    ::nfs::platform::RunWithRuntimeCleanup(
        [](void* payload) {
            auto& construction = *static_cast<Construction*>(payload);
            void* const self = construction.self;
            At<unsigned>(self, 0x0) = NFS_AT(rdata_008B1D98, 0x124);
            At<unsigned>(self, 0x10) = 6u;
            using PostFn = unsigned(unsigned second, unsigned first, unsigned target,
                                    unsigned sender);
            At<unsigned>(self,
                0x1c) =
                    ::nfs::CodeAt<PostFn>(0x007060b0u)(reinterpret_cast<unsigned>(self),
                        reinterpret_cast<unsigned>(&PursuitSpeechFlow::HandleEvent), 0x20d60dbfu, 0u);
            construction.complete = true;
        },
        [](void* payload) {
            auto& construction = *static_cast<Construction*>(payload);
            if (!construction.complete) {
                Speech_SpeechFlow::RestoreBaseTable(static_cast<Speech_SpeechFlow*>(construction.self));
            }
        }, &construction);
    return self;
}

// 71A420: native4 void thiscall1/RET4, literal registered message callback.
// Keep the wide draw/comparison and late manager +0xD8 reads in this whole body.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::HandleEvent(void* self, void* message) {
    void* const holder = At<void*>(message, 0x10);
    if (holder == nullptr) {
        return;
    }
    const unsigned kind = At<unsigned>(holder, 0x8);
    if (kind == 0x9au) {
        using PayloadFn = void* NFS_THISCALL(void* self, void* wanted);
        void* const payload =
            ::nfs::CodeAt<PayloadFn>(0x004b1d60u)(holder, nullptr);
        if (payload != nullptr && At<unsigned>(payload, 0x4) == 0x10u) {
            At<unsigned char>(self, 0x19) = 1;
        }
        return;
    }
    if (kind != 0xa0u) {
        return;
    }
    unsigned char* const speech =
        *reinterpret_cast<unsigned char* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (speech == nullptr || At<int>(speech, 0x158) <= 2) {
        return;
    }
    using DrawFn = long double(float scale);
    using CheckFn = bool NFS_THISCALL(void* self);
    using SinkFn = unsigned NFS_THISCALL(void* self);
    if (::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(1.0f) >
            *reinterpret_cast<const float*>(NFS_AT(sharedFloatHalf)) &&
        ::nfs::Named<CheckFn>(&::nfs::sweep03::RangeCheck1A4_1A8)(speech)) {
        ::nfs::Named<SinkFn>(&::nfs::sweepK::EmitDispPursuitEscalation_7171e0)(At<void*>(speech, 0xd8));
        return;
    }
    ::nfs::Named<SinkFn>(&::nfs::nis::Sink_717190)(At<void*>(speech, 0xd8));
}

// 7006F0: native4 void thiscall0/RET0, only the 8B1EBC/+1C specialization.
// State0 covers the held handler: 87F900 -> 7006A0 restores the base vptr
// both after normal unsubscribe and on native unwind.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::Destroy(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008B1D98, 0x124);
    void* const handler = At<void*>(self, 0x1c);
    struct Destruction {
        void* self;
        void* handler;
    } destruction{self, handler};
    ::nfs::platform::RunWithRuntimeCleanup(
        [](void* payload) {
            const auto& destruction = *static_cast<Destruction*>(payload);
            if (destruction.handler != nullptr) {
                ::nfs::message::Unsubscribe(
                    reinterpret_cast<unsigned>(destruction.handler));
            }
        },
        [](void* payload) {
            const auto& destruction = *static_cast<Destruction*>(payload);
            Speech_SpeechFlow::RestoreBaseTable(static_cast<Speech_SpeechFlow*>(destruction.self));
        }, &destruction);
}

// 700780: native4 void thiscall0/RET0, PursuitSpeechFlow slot5.
// Clear +14 before the virtual transition; publish the reset fields after it.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::Reset(void* self) {
    auto* const flow = static_cast<PursuitSpeechFlow*>(self);
    auto* const base = static_cast<Speech_SpeechFlow*>(self);
    At<unsigned>(self, 0x14) = 0u;
    using ChangeStateFn = void NFS_THISCALL(void* self, int state);
    At<ChangeStateFn*>(*static_cast<void**>(self), 0xc)(
        self, static_cast<int>(State::NoStep));
    base->currentState = static_cast<int>(State::Ready);
    base->field_c = 0u;
    flow->field_10 = 6u;
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0071e370, nfs::audio::PursuitSpeechFlow::Construct);
NFS_DIAGNOSTIC_CODE(0x0071e370, nfs::audio::PursuitSpeechFlow::Construct);
NFS_BIND_CODE(0x0071a420, nfs::audio::PursuitSpeechFlow::HandleEvent);
NFS_DIAGNOSTIC_CODE(0x0071a420, nfs::audio::PursuitSpeechFlow::HandleEvent);
NFS_BIND_CODE(0x007006f0, nfs::audio::PursuitSpeechFlow::Destroy);
NFS_DIAGNOSTIC_CODE(0x007006f0, nfs::audio::PursuitSpeechFlow::Destroy);
NFS_BIND_CODE(0x00700780, nfs::audio::PursuitSpeechFlow::Reset);
NFS_DIAGNOSTIC_CODE(0x00700780, nfs::audio::PursuitSpeechFlow::Reset);

NFS_BIND_CODE(0x007046d0,
    nfs::memory::DeleteOwnedStorage<0x007046d0, &nfs::audio::PursuitSpeechFlow::Destroy>);
NFS_DIAGNOSTIC_CODE(0x007046d0,
    nfs::memory::DeleteOwnedStorage<0x007046d0, &nfs::audio::PursuitSpeechFlow::Destroy>);
