#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/audio/legacy/class_008b1f28.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math { long double RandomScaled(float scale); }
namespace nfs::sweep28 { void PickCount_71db50(); }
namespace nfs::audio {
void NFS_THISCALL Answer_71aff0(void* self);
void NFS_THISCALL Reply_71ef50(void* self);
void* NFS_THISCALL GetRoadblock_704e00(void* self);
unsigned NFS_THISCALL Forward_717ae0(void* self);
namespace {
template <class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template <class Fn> Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using PlainFn = unsigned NFS_THISCALL(void* self);
using StepFn = void NFS_THISCALL(void* self);
using EventFn = void NFS_THISCALL(void* self, unsigned code);
using ObjectFn = void* NFS_THISCALL(void* self);
using CountFn = short NFS_THISCALL(void* self);
using FlagFn = unsigned char NFS_THISCALL(void* self);
using DrawFn = long double(float scale);
using TakeFn = void NFS_THISCALL(void* self, unsigned value);
using PassFn = void(unsigned value);
using AnswerFn = void();
using ForwardFn = unsigned NFS_THISCALL(void* self);
} // namespace

__attribute__((naked, noipa)) unsigned char NFS_THISCALL PacedSpeechFlowDefaultSlot2(const Class_008B1F28*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

// Keep both elapsed products and every comparison in this one wide chain.
bool Class_008B1F28::ResolvePacingDeadline(void* ai) {
    const unsigned flags = field_24;
    if ((flags & 0x40000u) == 0u) {
        return false;
    }
    const int now = NFS_OBJ(publishedWorldClockTicks);
    const long double sinceFirst =
        static_cast<long double>(now - At<int>(this, 0x14)) *
        NFS_OBJ(sharedQuarterMillisecond);
    const long double sinceSecond =
        static_cast<long double>(now - At<int>(this, 0x18)) *
        NFS_OBJ(sharedQuarterMillisecond);
    if ((flags & 8u) != 0u && (flags & 0x80u) != 0u) {
        void* const tuning = At<void*>(ai, 0x184);
        if (sinceSecond >= At<float>(tuning, 0x6c) &&
            sinceFirst >= At<float>(tuning, 0x6c)) {
            field_24 = flags & 0xfffbffffu;
        }
    }
    const unsigned middle = field_24;
    if ((middle & 8u) != 0u && (middle & 0x80u) == 0u) {
        void* const tuning = At<void*>(ai, 0x184);
        if (sinceSecond >= At<float>(tuning, 0x6c)) {
            field_24 = middle & 0xfffbffffu;
        }
    }
    const unsigned late = field_24;
    if ((late & 0x80u) != 0u && (late & 8u) == 0u) {
        void* const tuning = At<void*>(ai, 0x184);
        if (sinceFirst >= At<float>(tuning, 0x6c) && (late & 2u) != 0u) {
            void* const cop = ::nfs::audio::PursuitSpeechFlow::SelectActive(ai, 0, 1);
            if (cop != nullptr) {
                Slot<PlainFn>(cop, 0xe0)(cop);
            }
        }
    }
    return (field_24 & 0x40000u) == 0u;
}

void Class_008B1F28::DispatchPacingSpeech(void* ai, void* roadblock) {
    void* const second = ::nfs::audio::PursuitSpeechFlow::SelectPursuer(ai, 2);
    void* const third = ::nfs::audio::PursuitSpeechFlow::SelectPursuer(ai, 0);
    if (Slot<CountFn>(roadblock, 0x28)(roadblock) > 0 ||
        Slot<CountFn>(roadblock, 0x2c)(roadblock) > 0 ||
        (At<unsigned char>(this, 0x24) & 0x80u) != 0u) {
        if (second != nullptr &&
            ::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(1.0f) >
                NFS_OBJ(sharedFloatHalf)) {
            const unsigned bit =
                (field_24 >> 4) & 0xffffff01u;
            Slot<TakeFn>(second, 0x168)(second, bit);
        } else {
            ::nfs::CodeAt<PassFn>(0x0071db00u)(
                (field_24 >> 4) & 0xffffff01u);
        }
    } else {
        const bool held = Slot<CountFn>(roadblock, 0x48)(roadblock) > 0;
        if (!held && ::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(1.0f) >
                         NFS_OBJ(sharedFloatHalf)) {
            ::nfs::Named<ForwardFn>(&::nfs::audio::Forward_717ae0)(At<void*>(ai, 0xd8));
            ::nfs::Named<ForwardFn>(&::nfs::audio::Forward_717ae0)(At<void*>(ai, 0xd8));
        } else {
            if (!held && second != nullptr &&
                ::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(1.0f) >
                    NFS_OBJ(sharedFloatHalf)) {
                Slot<PlainFn>(second, 0x170)(second);
            } else {
                ::nfs::Named<AnswerFn>(&::nfs::sweep28::PickCount_71db50)();
            }
            if (third != nullptr &&
                Slot<FlagFn>(third, 0x19c)(third) != 0) {
                Slot<PlainFn>(third, 0x174)(third);
            } else {
                ::nfs::Named<ForwardFn>(&::nfs::audio::Forward_717ae0)(At<void*>(ai, 0xd8));
            }
        }
    }
    field_24 &= 0xefffffffu;
}

void Class_008B1F28::PublishPacingRequest() {
    const unsigned last = field_24;
    if ((last & 0x88u) != 0u && (last & 0x10000000u) == 0u) {
        field_24 = last | 0x20000u;
        field_1c = NFS_OBJ(publishedWorldClockTicks);
    }
}

// 0x0071F1B0: no formal reply; ownership of the roadblock subject is opaque.
void NFS_THISCALL Class_008B1F28::Pace(Class_008B1F28* flow) {
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (ai == nullptr) return;
    if (!flow->ResolvePacingDeadline(ai)) return;
    void* const roadblock = ::nfs::Named<ObjectFn>(&GetRoadblock_704e00)(ai);
    if (roadblock != nullptr) flow->DispatchPacingSpeech(ai, roadblock);
    flow->PublishPacingRequest();
}

// 0x0071F410: the final pacing gate is read after all earlier callbacks.
void NFS_THISCALL Class_008B1F28::Update(Class_008B1F28* flow) {
    const int state = At<int>(Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI())), 0x138u);
    if (state != 2 && state != 0x29a) {
        Slot<EventFn>(flow, 0xcu)(flow, 0x3e7u);
        return;
    }
    void* const history = &::nfs::audio::SharedSpeechHistory();
    if ((flow->field_24 & 0x200u) == 0) {
        if (static_cast<Speech_EventHistory*>(history)->UseCount(0x53u) > 0 ||
            static_cast<Speech_EventHistory*>(history)->UseCount(0x42u) > 0) {
            ::nfs::Named<StepFn>(&::nfs::audio::Answer_71aff0)(flow);
        }
    }
    const unsigned flags = flow->field_24;
    if ((flags & 0x10000000u) != 0 && (flags & 0x88u) == 0) {
        if ((flags & 0x2u) != 0) {
            ::nfs::CodeAt<StepFn>(0x0071b170u)(flow);
        } else if ((flags & 0x1u) != 0) {
            ::nfs::Named<StepFn>(&::nfs::audio::Reply_71ef50)(flow);
        }
    }
    if ((flow->field_24 & 0x40000u) != 0) {
        Pace(flow);
    }
}
} // namespace nfs::audio
NFS_BIND_CODE(0x0071f1b0, nfs::audio::Class_008B1F28::Pace);
NFS_DIAGNOSTIC_CODE(0x0071f1b0, nfs::audio::Class_008B1F28::Pace);
NFS_BIND_CODE(0x0071f410, nfs::audio::Class_008B1F28::Update);
NFS_DIAGNOSTIC_CODE(0x0071f410, nfs::audio::Class_008B1F28::Update);

NFS_BIND_CODE(0x00700cb0, nfs::audio::PacedSpeechFlowDefaultSlot2);
NFS_DIAGNOSTIC_CODE(0x00700cb0, nfs::audio::PacedSpeechFlowDefaultSlot2);
