#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/race/status/race_publication.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/race/parameters/race_parameters.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
bool NFS_THISCALL IsCopSpeechBusy_4bac70(void* self);
using IsCopSpeechBusyFn = bool NFS_THISCALL(void* self);
unsigned char Speech_Manager_IsCopSpeechPlaying(unsigned value);
}
namespace nfs::sweep03 { bool CdeclFindByField8(unsigned key); }
namespace nfs::sweep28 {
}
namespace nfs::sweepK { unsigned NFS_THISCALL EmitDispPursuitEscalation_7171e0(void* self); }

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
using PlainFn = void NFS_THISCALL(void* self);
using StateFn = void NFS_THISCALL(void* self, unsigned state);

bool Heard(unsigned event) {
    using BusyFn = bool(unsigned key);
    using PlayingFn = unsigned char(unsigned value);
    return ::nfs::Named<BusyFn>(&::nfs::sweep03::CdeclFindByField8)(event) ||
           ::nfs::Named<PlayingFn>(&::nfs::audio::Speech_Manager_IsCopSpeechPlaying)(event) != 0;
}

// These two policies have deliberately different null/bit3/busy results.
inline bool CopChannelFree() {
    void* const manager = *reinterpret_cast<void* const*>(NFS_AT(bss_00992230));
    if (manager == nullptr) {
        return false;
    }
    if ((At<unsigned>(manager, 0x28) >> 3 & 1u) != 0u) {
        return true;
    }
    return ::nfs::Named<IsCopSpeechBusyFn>(&::nfs::audio::IsCopSpeechBusy_4bac70)(
               At<unsigned char*>(manager, 0x2c) + 0x4) == 0;
}

bool SpeechQuiet() {
    void* const speech = NFS_OBJ(bss_00992230);
    if (speech == nullptr) {
        return true;
    }
    if (((At<unsigned>(speech, 0x28) >> 3) & 1u) != 0u) {
        return false;
    }
    return ::nfs::Named<IsCopSpeechBusyFn>(&::nfs::audio::IsCopSpeechBusy_4bac70)(
               At<unsigned char*>(speech, 0x2c) + 4) != 0;
}
} // namespace

// 7046F0: native4 void thiscall0/RET0; the manager pointer is required.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepReady(PursuitSpeechFlow* flow) {
    if (At<int>(Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI())), 0x1d4) == 0) {
        Slot<StateFn>(flow, 0xc)(flow, static_cast<unsigned>(State::Selection));
    }
}

// 719B30: native4 void thiscall0/RET0, state1 selection and priority rules.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepSelection(PursuitSpeechFlow* flow) {
    unsigned char* const speech =
        *reinterpret_cast<unsigned char* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    const unsigned first = At<unsigned>(speech, 0x5c);
    if (At<int>(speech, 0x1d4) == 2 || first == 0u ||
        static_cast<unsigned>(
            static_cast<int>(At<unsigned>(speech, 0x60) - first) >> 3) < 1u) {
        Slot<PlainFn>(flow, 0x14)(flow);
        return;
    }
    if (At<unsigned>(speech, 0x130) == 0u) {
        return;
    }
    unsigned char* const tuning = At<unsigned char*>(speech, 0x184);
    if (At<float>(speech, 0x140) < At<float>(tuning, 0x74)) {
        return;
    }
    flow->SelectSpeechChoice(speech, tuning);
    flow->PublishSelectedState();
}

void PursuitSpeechFlow::SelectSpeechChoice(unsigned char* speech, unsigned char* tuning) {
    const int elapsed = *reinterpret_cast<const int*>(NFS_AT(publishedWorldClockTicks)) -
                        At<int>(speech, 0x1e4);
    if (At<float>(speech, 0x1dc) < At<float>(tuning, 0x68) &&
        At<float>(speech, 0x1e0) >= At<float>(tuning, 0x34) &&
        static_cast<long double>(elapsed) *
                *reinterpret_cast<const float*>(NFS_AT(sharedQuarterMillisecond)) <
            At<float>(tuning, 0x38) &&
        At<float>(speech, 0x108) >=
            *reinterpret_cast<const float*>(NFS_AT(sharedFloat35)) &&
        ((At<unsigned>(speech, 0x54) >> 5) & 1u) == 0u) {
        field_10 = 2u;
    }
    if (((At<unsigned>(speech, 0x54) >> 8) & 1u) != 0u) {
        field_10 = 0u;
    }
    void* const parameters = At<void*>(
        *reinterpret_cast<void* const*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
    if (parameters != nullptr &&
        static_cast<unsigned char>(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->ReadFlag(0x2b1f54f6u, 7u)) != 0) {
        field_10 = 4u;
    }
    using HeatFn = long double NFS_THISCALL(void* self);
    if (::nfs::CodeAt<HeatFn>(0x00715b90u)(speech) <
            *reinterpret_cast<const float*>(NFS_AT(sharedFloatTen)) &&
        field_10 != 4u) {
        field_10 = 1u;
    }
}

void PursuitSpeechFlow::PublishSelectedState() {
    State state = State::Escalation;
    switch (field_10) {
    case 0: state = State::CopSpeech; break;
    case 1: state = State::Spotting; break;
    case 2: state = State::Engagement; break;
    case 5: state = State::Spotting; break;
    case 6: state = State::Spotting; break;
    default: break;
    }
    Slot<StateFn>(this, 0xc)(this, static_cast<unsigned>(state));
}

// 704740: native4 void thiscall0/RET0; fresh count after channel callback.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepPending(PursuitSpeechFlow* flow) {
    void* const pursuit = *reinterpret_cast<void* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (flow->field_c == 0u) {
        const int state = At<int>(pursuit, 0x1d4);
        if (state == 2) {
            Slot<StateFn>(flow, 0xc)(flow, static_cast<unsigned>(State::ModeTwoExit));
            return;
        }
        if (state == 3) {
            Slot<StateFn>(flow, 0xc)(flow, static_cast<unsigned>(State::ModeThreeExit));
            return;
        }
        if (At<short>(pursuit, 0x148) > 0) {
            Slot<StateFn>(flow, 0xc)(flow, static_cast<unsigned>(State::CopSpeech));
            flow->field_c = 0u;
            return;
        }
    }
    if (!CopChannelFree() && flow->field_c != 0u) {
        Slot<PlainFn>(flow, 0x14)(flow);
        Slot<StateFn>(flow, 0xc)(flow, static_cast<unsigned>(State::Ready));
        flow->field_c = 0u;
    }
}

// 70A200: native4 void thiscall0/RET0; event retirement and timed stop.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepRetirement(PursuitSpeechFlow* flow) {
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    const unsigned phase = At<unsigned>(ai, 0x1d4);
    if (phase == 2u) {
        Slot<StateFn>(flow, 0xc)(flow, static_cast<unsigned>(State::ModeTwoExit));
        return;
    }
    if (phase == 3u) {
        Slot<StateFn>(flow, 0xc)(flow, static_cast<unsigned>(State::ModeThreeExit));
        return;
    }
    if (flow->field_c != 0u) {
        if (flow->FinishRetirement(ai)) {
            return;
        }
    } else {
        flow->BeginRetirement(ai);
    }
    if (flow->field_c == 0u) {
        Slot<StateFn>(flow, 0xc)(flow, static_cast<unsigned>(State::NoStep));
        flow->field_c = 0u;
    }
}

void PursuitSpeechFlow::BeginRetirement(void* ai) {
    const bool heard = Heard(0x9au) || Heard(0x3au) || Heard(0x3bu) ||
                       Heard(0xaeu);
    if (heard) {
        const unsigned stamp = At<unsigned>(ai, 0x214);
        const int ticks = static_cast<int>(Global<unsigned>(NFS_AT(publishedWorldClockTicks)) - stamp);
        if (static_cast<long double>(ticks) * NFS_OBJ(sharedQuarterMillisecond) >
                NFS_OBJ(sharedUnitAndBaseInterface, .unity) ||
            At<float>(ai, 0x108) < NFS_OBJ(sharedFloatTen)) {
            void* const voice = At<void*>(ai, 0xdc);
            if (voice != nullptr) {
                Slot<PlainFn>(voice, 0x18)(voice);
                ++field_c;
            }
        }
    }
}

bool PursuitSpeechFlow::FinishRetirement(void* ai) {
    const unsigned stamp = At<unsigned>(ai, 0x214);
    const int ticks = static_cast<int>(Global<unsigned>(NFS_AT(publishedWorldClockTicks)) - stamp);
    if (static_cast<long double>(ticks) * NFS_OBJ(sharedQuarterMillisecond) >=
        At<float>(At<void*>(ai, 0x184), 0x90)) {
        void* const voice = At<void*>(ai, 0xdc);
        if (voice != nullptr) {
            Slot<PlainFn>(voice, 0x18)(voice);
            Slot<StateFn>(this, 0xc)(this, static_cast<unsigned>(State::Completion));
            field_c = 0u;
            return true;
        }
    }
    return false;
}

// 71A390/71A3D0: native4 void thiscall0/RET0. Null manager keeps state.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepModeTwoExit(PursuitSpeechFlow* flow) {
    void* const speech = *reinterpret_cast<void* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (speech == nullptr) {
        return;
    }
    void* const cop = ::nfs::audio::PursuitSpeechFlow::SelectActive(speech, 0, 0);
    if (cop != nullptr) {
        Slot<PlainFn>(cop, 0x108)(cop);
    }
    Slot<StateFn>(flow, 0xc)(flow, static_cast<unsigned>(State::NoStep));
    Slot<PlainFn>(flow, 0x14)(flow);
}

__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepModeThreeExit(PursuitSpeechFlow* flow) {
    void* const speech = *reinterpret_cast<void* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (speech == nullptr) {
        return;
    }
    using EmitFn = unsigned NFS_THISCALL(void* self);
    void* const cop = ::nfs::audio::SoundAI::FindClosestCop(speech, 0, 1);
    if (cop != nullptr) {
        Slot<PlainFn>(cop, 0x13c)(cop);
    }
    ::nfs::Named<EmitFn>(&::nfs::sweepK::EmitDispPursuitEscalation_7171e0)(At<void*>(speech, 0xd8));
    Slot<StateFn>(flow, 0xc)(flow, static_cast<unsigned>(State::NoStep));
    Slot<PlainFn>(flow, 0x14)(flow);
}

// 70A380: native4 void thiscall0/RET0, state999 notification/finalization.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL PursuitSpeechFlow::StepCompletion(PursuitSpeechFlow* flow) {
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (flow->field_c != 0u) {
        flow->FinishCompletion();
        return;
    }
    flow->BeginCompletion(ai);
}

void PursuitSpeechFlow::BeginCompletion(void* ai) {
    void* const voice = At<void*>(ai, 0xdc);
    if (At<float>(ai, 0x108) >= NFS_OBJ(sharedFloat60) &&
        voice != nullptr && field_10 > 5u) {
        Slot<PlainFn>(voice, 0x88)(voice);
    }
    void* attribute = At<void*>(ai, 0x184);
    if (At<int>(ai, 0x104) <
            static_cast<int>(At<signed char>(attribute, 0xb0)) &&
        !(At<float>(ai, 0x140) >= At<float>(attribute, 0x94)) &&
        voice != nullptr) {
        const unsigned state = field_10;
        if (state != 1u && state != 5u) {
            Slot<PlainFn>(voice, 0x8c)(voice);
        }
    }
    attribute = At<void*>(ai, 0x184);
    if (At<int>(ai, 0x150) >= At<int>(attribute, 0x88)) {
        const unsigned state = field_10;
        if (state != 1u && state != 5u) {
            void* const cop =
                ::nfs::audio::SoundAI::FindClosestCop(ai, 1, 1);
            if (cop != nullptr) {
                Slot<PlainFn>(cop, 0xc4)(cop);
            }
        }
    }
    ++field_c;
}

void PursuitSpeechFlow::FinishCompletion() {
    if (SpeechQuiet() && field_c != 0u) {
        Slot<StateFn>(this, 0xc)(this, static_cast<unsigned>(State::NoStep));
        field_c = 0u;
        At<unsigned>(this, 0x14) = 0u;
    }
}
} // namespace nfs::audio

NFS_BIND_CODE(0x007046f0, nfs::audio::PursuitSpeechFlow::StepReady);
NFS_DIAGNOSTIC_CODE(0x007046f0, nfs::audio::PursuitSpeechFlow::StepReady);
NFS_BIND_CODE(0x00719b30, nfs::audio::PursuitSpeechFlow::StepSelection);
NFS_DIAGNOSTIC_CODE(0x00719b30, nfs::audio::PursuitSpeechFlow::StepSelection);
NFS_BIND_CODE(0x00704740, nfs::audio::PursuitSpeechFlow::StepPending);
NFS_DIAGNOSTIC_CODE(0x00704740, nfs::audio::PursuitSpeechFlow::StepPending);
NFS_BIND_CODE(0x0070a200, nfs::audio::PursuitSpeechFlow::StepRetirement);
NFS_DIAGNOSTIC_CODE(0x0070a200, nfs::audio::PursuitSpeechFlow::StepRetirement);
NFS_BIND_CODE(0x0071a390, nfs::audio::PursuitSpeechFlow::StepModeTwoExit);
NFS_DIAGNOSTIC_CODE(0x0071a390, nfs::audio::PursuitSpeechFlow::StepModeTwoExit);
NFS_BIND_CODE(0x0071a3d0, nfs::audio::PursuitSpeechFlow::StepModeThreeExit);
NFS_DIAGNOSTIC_CODE(0x0071a3d0, nfs::audio::PursuitSpeechFlow::StepModeThreeExit);
NFS_BIND_CODE(0x0070a380, nfs::audio::PursuitSpeechFlow::StepCompletion);
NFS_DIAGNOSTIC_CODE(0x0070a380, nfs::audio::PursuitSpeechFlow::StepCompletion);
