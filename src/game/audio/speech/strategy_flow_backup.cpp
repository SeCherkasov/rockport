#include "core/original_data/shared/audio_frontend_mixed_scalars.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/speech_strategyflow.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "game/containers/partition_sort.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
bool CopSpeechFree_7040c0();
unsigned char NFS_THISCALL SoundAI_IsHighIntensity(void* self);
}
namespace nfs::math { long double RandomScaled(float scale); }
namespace nfs::shape32 { void NFS_THISCALL ReleaseWordVector(void* self); }
namespace nfs::sweepK { unsigned NFS_THISCALL EmitDispBUETA_717860(void* self); }

namespace nfs::audio {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}
using StateFn = void NFS_THISCALL(void* self, int state);
using ByteFn = unsigned char NFS_THISCALL(void* self);
// These accepted source declarations have ignored replies; no new reply is inferred.
using IgnoredReplyFn = unsigned NFS_THISCALL(void* self);

unsigned Words(void* const* first, void* const* last) {
    return static_cast<unsigned>(
        static_cast<int>(reinterpret_cast<const unsigned char*>(last) -
                         reinterpret_cast<const unsigned char*>(first)) >> 2);
}

void Hush(void* ai) {
    ::nfs::sweepK::EmitDispBUETA_717860(At<void*>(ai, 0xd8));
}
} // namespace

// 71E480: native4 void thiscall0/RET0; normal-path scratch cleanup only.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL Speech_StrategyFlow::RequestBackup(void* self) {
    auto* const flow = static_cast<Speech_StrategyFlow*>(self);
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (At<int>(ai, 0x1d4) == 2 || At<int>(ai, 0x138) != 2) {
        Slot<StateFn>(self, 0xc)(self, 999);
        return;
    }
    void* const target = At<void*>(ai, 0x130);
    if (target == nullptr) {
        return;
    }
    if (::nfs::audio::CopSpeechFree_7040c0() != 0 || At<int>(self, 0xc) != 0) {
        flow->RetireBackupRequest();
        return;
    }
    unsigned gathered[5] = {NFS_AT(rdata_008B264C, 0xc), 0u, 0u, 0u, 0u};
    GatherBackupPursuers(ai, &gathered[1]);
    void** const first = reinterpret_cast<void**>(gathered[2]);
    void** const last = reinterpret_cast<void**>(gathered[3]);
    if (first == nullptr || Words(first, last) == 0u) {
        ::nfs::shape32::ReleaseWordVector(gathered);
        return;
    }
    if (Words(first, last) > 1u) {
        ::nfs::containers::PartitionSort::SortAllPursuitWords(first, last);
    }
    void* const cop = *first;
    if (cop == nullptr) {
        ::nfs::shape32::ReleaseWordVector(gathered);
        flow->RetireBackupRequest();
        return;
    }
    flow->PublishBackupCall(ai, target, cop);
    At<int>(self, 0xc) += 1;
    ::nfs::shape32::ReleaseWordVector(gathered);
}

void Speech_StrategyFlow::GatherBackupPursuers(void* ai, void* body) {
    using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(
        body, static_cast<const SoundAI*>(ai)->PursuerCount());
    using PushFn = void NFS_THISCALL(void* self, const void* value);
    for (unsigned char* entry = At<unsigned char*>(ai, 0x5c);
         entry != At<unsigned char*>(ai, 0x60); entry += 8) {
        void* cop = At<void*>(entry, 0x4);
        if (Slot<ByteFn>(cop, 0x60)(cop) != 0) {
            ::nfs::CodeAt<PushFn>(0x00713750u)(body, &cop);
        }
    }
}

// Keep the two wide reach calls and elapsed-time comparison in this operation.
void Speech_StrategyFlow::PublishBackupCall(void* ai, void* target, void* cop) {
    using ReachFn = long double NFS_THISCALL(void* self);
    using AnswerFn = void();
    const bool close =
        Slot<ReachFn>(target, 0x120)(target) > NFS_OBJ(sharedFloatTen) &&
        Slot<ReachFn>(target, 0x120)(target) < NFS_OBJ(sharedNumeric200);
    auto* const pending = &::nfs::audio::SharedSpeechHistory();
    if (pending->UseCount(0xa1) == 0 && ::nfs::audio::SoundAI_IsHighIntensity(ai) == 0) {
        Slot<IgnoredReplyFn>(cop, 0x94)(cop);
        if (RefuseBackupCall(close)) {
            Hush(ai);
        } else {
            WarnBackupCop(ai, cop);
        }
    } else if (pending->UseCount(0x43) == 0 || At<int>(ai, 0x1f0) > 1) {
        Slot<StateFn>(cop, 0x98)(cop, field_30);
        if (RefuseBackupCall(close)) {
            Hush(ai);
        } else {
            WarnBackupCop(ai, cop);
        }
    } else if (pending->UseCount(0x49) != 0 || ::nfs::audio::SoundAI_IsHighIntensity(ai) != 0) {
        Slot<IgnoredReplyFn>(cop, 0x148)(cop);
        if ((field_10 & 2u) != 0u) {
            CallBackupCop(ai, cop);
        } else {
            Hush(ai);
            void* const partner = At<void*>(ai, 0xe0);
            if (partner != nullptr &&
                ::nfs::math::RandomScaled(1.0f) > NFS_OBJ(sharedFloatHalf)) {
                void* const again = At<void*>(ai, 0xe0);
                Slot<IgnoredReplyFn>(again, 0x210)(again);
            } else {
                ::nfs::CodeAt<AnswerFn>(0x0071dba0u)();
            }
            ::nfs::CodeAt<AnswerFn>(0x0071dbe0u)();
        }
    } else {
        const int elapsed = NFS_OBJ(publishedWorldClockTicks) - field_34;
        void* const tuning = At<void*>(ai, 0x184);
        if (static_cast<long double>(elapsed) * NFS_OBJ(sharedQuarterMillisecond) >=
                At<float>(tuning, 0x40) && field_38 == field_30) {
            Slot<StateFn>(cop, 0xf0)(cop, field_38);
        } else {
            Slot<StateFn>(cop, 0x98)(cop, field_30);
        }
        if (RefuseBackupCall(close)) {
            Hush(ai);
        } else {
            CallBackupCop(ai, cop);
        }
    }
}

void Speech_StrategyFlow::RetireBackupRequest() {
    if (At<int>(this, 0xc) == 0 || ::nfs::audio::CopSpeechFree_7040c0() != 0) {
        return;
    }
    const int state = At<int>(this, 0x8);
    At<int>(this, 0xc) = 0;
    Slot<StateFn>(this, 0xc)(this, state);
}

// This is the pre-existing RNG/refusal boundary; no FP value crosses it.
bool Speech_StrategyFlow::RefuseBackupCall(bool close) {
    if (!close || !(::nfs::math::RandomScaled(1.0f) > NFS_OBJ(sharedFloatHalf))) {
        return false;
    }
    return (field_10 & 2u) == 0u;
}

void Speech_StrategyFlow::WarnBackupCop(void* ai, void* cop) {
    using WarnFn = void NFS_THISCALL(void* self, void* cop, int quiet, int state);
    const int quiet = static_cast<int>(~(field_10 >> 1) & 1u);
    ::nfs::CodeAt<WarnFn>(0x00717090u)(At<void*>(ai, 0xd8), cop, quiet, field_30);
    if ((field_10 & 2u) != 0u) {
        Slot<IgnoredReplyFn>(cop, 0xec)(cop);
    }
}

void Speech_StrategyFlow::CallBackupCop(void* ai, void* cop) {
    using CallFn = void NFS_THISCALL(void* self, void* cop, int quiet);
    const int quiet = static_cast<int>(~(field_10 >> 1) & 1u);
    ::nfs::CodeAt<CallFn>(0x007173e0u)(At<void*>(ai, 0xd8), cop, quiet);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0071e480, nfs::audio::Speech_StrategyFlow::RequestBackup);
NFS_DIAGNOSTIC_CODE(0x0071e480, nfs::audio::Speech_StrategyFlow::RequestBackup);
