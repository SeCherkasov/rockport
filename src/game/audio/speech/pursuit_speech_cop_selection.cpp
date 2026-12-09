#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
bool CopSpeechFree_7040c0();
bool NFS_THISCALL IsCopSpeechBusy_4bac70(void* self);
using IsCopSpeechBusy_4bac70Fn = bool NFS_THISCALL(void* self);
unsigned NFS_THISCALL Forward_717500(void* self);
unsigned char NFS_THISCALL Assign_713310(void* self, void* cop);
}
namespace nfs::math { long double RandomScaled(float scale); }
namespace nfs::sweep28 {
}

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
using StateFn = void NFS_THISCALL(void* self, int state);
using PlainSlotFn = void NFS_THISCALL(void* self);
using ByteSlotFn = unsigned char NFS_THISCALL(void* self);
using IdFn = unsigned NFS_THISCALL(void* self);
using AcceptFn = unsigned char NFS_THISCALL(void* self, void* cop);
using DrawFn = long double(float scale);
} // namespace

// 719CC0: native4 void thiscall0/RET0. Other modes still enter this state.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepSpotting(PursuitSpeechFlow* flow) {
    unsigned char* const speech =
        *reinterpret_cast<unsigned char* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    const int mode = At<int>(speech, 0x1d4);
    if (mode == 2) {
        Slot<StateFn>(flow, 0xc)(flow, static_cast<int>(State::ModeTwoExit));
        return;
    }
    if (mode == 3) {
        Slot<StateFn>(flow, 0xc)(flow, static_cast<int>(State::ModeThreeExit));
        return;
    }
    if (flow->field_c != 0u) {
        if (!flow->AdvanceCopSpeechDeadline(speech)) {
            flow->FinishSpotting();
        }
        return;
    }
    flow->BeginSpotting(speech);
}

// 719F20: native4 void thiscall0/RET0. Its mode gate differs from Spotting.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepEngagement(PursuitSpeechFlow* flow) {
    unsigned char* const speech =
        *reinterpret_cast<unsigned char* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    const int mode = At<int>(speech, 0x1d4);
    if (mode != 0 && mode != 1) {
        if (mode == 2) {
            Slot<StateFn>(flow, 0xc)(flow, static_cast<int>(State::ModeTwoExit));
        } else if (mode == 3) {
            Slot<StateFn>(flow, 0xc)(flow, static_cast<int>(State::ModeThreeExit));
        }
        return;
    }
    if (flow->field_c == 0u) {
        if (flow->SelectEngagementCop(speech)) {
            flow->PublishEngagement(speech);
        }
        return;
    }
    if (!flow->AdvanceCopSpeechDeadline(speech)) {
        flow->FinishEngagement(speech);
    }
}

void PursuitSpeechFlow::BeginSpotting(unsigned char* speech) {
    void* const cop = ::nfs::audio::SoundAI::FindClosestCop(speech, 0, 0);
    if (cop == nullptr ||
        (Slot<ByteSlotFn>(cop, 0x19c)(cop) == 0 &&
         ::nfs::Named<AcceptFn>(&::nfs::audio::Assign_713310)(speech, cop) == 0) ||
        Slot<ByteSlotFn>(cop, 0x1a0)(cop) != 0) {
        Slot<StateFn>(this, 0xc)(this, static_cast<int>(State::Ready));
        return;
    }
    if (field_10 == 3u) {
        Slot<PlainSlotFn>(cop, 0xe8)(cop);
        ++field_c;
        return;
    }
    HandoverSpottingCop(speech, cop);
    PublishSpottingSelection(speech, cop);
}

void PursuitSpeechFlow::HandoverSpottingCop(unsigned char* speech, void* cop) {
    if (field_18 != 0) {
        if (field_1a > 0) {
            const int id = field_1a;
            if (static_cast<int>(Slot<IdFn>(cop, 0x30)(cop)) != id) {
                void* const other = ::nfs::audio::SoundAI::FindCopById(
                    speech, static_cast<unsigned>(id));
                if (other != nullptr) {
                    using HandFn = void NFS_THISCALL(void* self, void* to);
                    Slot<HandFn>(cop, 0x198)(cop, other);
                }
            }
        }
        field_18 = 0;
    }
}

void PursuitSpeechFlow::PublishSpottingSelection(unsigned char* speech, void* cop) {
    Slot<PlainSlotFn>(cop, 0x80)(cop);
    field_1a =
        static_cast<short>(Slot<IdFn>(cop, 0x30)(cop));
    if (At<void*>(speech, 0xdc) == nullptr) {
        ::nfs::Named<AcceptFn>(&::nfs::audio::Assign_713310)(speech, cop);
    }
    void* const dispatch = At<void*>(speech, 0xd8);
    if (dispatch != nullptr) {
        using ForwardFn = unsigned NFS_THISCALL(void* self);
        ::nfs::Named<ForwardFn>(&::nfs::audio::Forward_717500)(dispatch);
    }
    const unsigned choice = field_10;
    if (choice != 1 && choice != 5) {
        Slot<PlainSlotFn>(cop, 0x84)(cop);
    }
    if (field_10 == 5u) {
        Slot<StateFn>(this, 0xc)(this, static_cast<int>(State::Completion));
        return;
    }
    const int count = At<int>(speech, 0x158);
    if (count > 1) {
        if (count <= 2) {
            Slot<PlainSlotFn>(cop, 0x138)(cop);
        } else {
            void* const random =
                ::nfs::audio::PursuitSpeechFlow::SelectActive(speech, 1, 0);
            if (random != nullptr) {
                const unsigned kind = Slot<IdFn>(random, 0x28)(random);
                if (kind != Slot<IdFn>(cop, 0x28)(cop)) {
                    Slot<PlainSlotFn>(random, 0x20)(random);
                } else {
                    void* const again = At<void*>(speech, 0xd8);
                    Slot<PlainSlotFn>(again, 0x20)(again);
                }
            }
        }
        field_10 = 3u;
    }
    ++field_c;
}

void PursuitSpeechFlow::FinishSpotting() {
    using FreeFn = bool();
    if (::nfs::Named<FreeFn>(&::nfs::audio::CopSpeechFree_7040c0)() ||
        field_c == 0u ||
        field_18 != 0) {
        return;
    }
    Slot<StateFn>(this, 0xc)(this, static_cast<int>(State::Completion));
    field_c = 0u;
    return;
}

bool PursuitSpeechFlow::SelectEngagementCop(unsigned char* speech) {
    unsigned char* const tuning = At<unsigned char*>(speech, 0x184);
    if (At<int>(speech, 0x104) <
            static_cast<int>(At<signed char>(tuning, 0xb0)) &&
        !(At<float>(speech, 0x140) >= At<float>(tuning, 0x94)) &&
        At<int>(speech, 0x1e8) != 0x40) {
        void* const cop = ::nfs::audio::SoundAI::FindClosestCop(speech, 0, 0);
        if (cop == nullptr) {
            return false;
        }
        At<void*>(this, 0x14) = cop;
        Slot<PlainSlotFn>(cop, 0x118)(cop);
    } else {
        void* const cop = ::nfs::audio::SoundAI::FindClosestCop(speech, 0, 1);
        if (cop == nullptr) {
            return false;
        }
        At<void*>(this, 0x14) = cop;
        Slot<PlainSlotFn>(cop, 0x14c)(cop);
    }
    return true;
}

// Both wide random replies/comparisons remain in this one publication stage.
void PursuitSpeechFlow::PublishEngagement(unsigned char* speech) {
    const float chance = *reinterpret_cast<const float*>(NFS_AT(sharedFloatHalf));
    if (::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(1.0f) > chance) {
        void* const picked = At<void*>(this, 0x14);
        Slot<PlainSlotFn>(picked, 0x84)(picked);
    }
    const long double draw = ::nfs::Named<DrawFn>(&::nfs::math::RandomScaled)(1.0f);
    void* const dispatch = At<void*>(speech, 0xd8);
    if (draw > *reinterpret_cast<const float*>(NFS_AT(sharedFloatHalf))) {
        using ForwardFn = unsigned NFS_THISCALL(void* self);
        ::nfs::Named<ForwardFn>(&::nfs::audio::Forward_717500)(dispatch);
    } else {
        Slot<PlainSlotFn>(dispatch, 0x4)(dispatch);
    }
    void* const near = ::nfs::audio::SoundAI::FindClosestCop(speech, 0, 1);
    void* const picked = At<void*>(this, 0x14);
    if (near != nullptr) {
        bool other = true;
        if (picked != nullptr) {
            const unsigned id = Slot<IdFn>(near, 0x30)(near);
            other = id != Slot<IdFn>(picked, 0x30)(picked);
        }
        if (other) {
            Slot<PlainSlotFn>(near, 0x120)(near);
        }
    }
    ++field_c;
    return;
}

void PursuitSpeechFlow::FinishEngagement(unsigned char* speech) {
    void* const speaker = *reinterpret_cast<void* const*>(NFS_AT(bss_00992230));
    if (speaker != nullptr) {
        if (((At<unsigned>(speaker, 0x28) >> 3) & 1u) != 0u) {
            return;
        }
        if (::nfs::Named<::nfs::audio::IsCopSpeechBusy_4bac70Fn>(&::nfs::audio::IsCopSpeechBusy_4bac70)(
                At<unsigned char*>(speaker, 0x2c) + 4) == 0) {
            return;
        }
    }
    if (field_c == 0u) {
        return;
    }
    if (At<short>(speech, 0x148) > 0) {
        Slot<StateFn>(this, 0xc)(this, static_cast<int>(State::CopSpeech));
        field_c = 0u;
        return;
    }
    void* const picked = At<void*>(this, 0x14);
    if (picked != nullptr) {
        Slot<PlainSlotFn>(picked, 0xd4)(picked);
    }
    Slot<StateFn>(this, 0xc)(this, static_cast<int>(State::Pending));
    field_c = 0u;
}

} // namespace nfs::audio

NFS_BIND_CODE(0x00719cc0, nfs::audio::PursuitSpeechFlow::StepSpotting);
NFS_DIAGNOSTIC_CODE(0x00719cc0, nfs::audio::PursuitSpeechFlow::StepSpotting);
NFS_BIND_CODE(0x00719f20, nfs::audio::PursuitSpeechFlow::StepEngagement);
NFS_DIAGNOSTIC_CODE(0x00719f20, nfs::audio::PursuitSpeechFlow::StepEngagement);
