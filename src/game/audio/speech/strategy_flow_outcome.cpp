#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/speech/speech_strategyflow.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
bool NFS_THISCALL IsCopSpeechBusy_4bac70(void* self);
bool CopSpeechFree_7040c0();
}
namespace nfs::shape32 { void NFS_THISCALL ReleaseWordVector(void* self); }
namespace nfs::sweep28 {
}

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
using ActionFn = void NFS_THISCALL(void* self);
using StateFn = void NFS_THISCALL(void* self, int state);
using ByteFn = unsigned char NFS_THISCALL(void* self);
using AnswerFn = unsigned NFS_THISCALL(void* self);
using WordFn = void NFS_THISCALL(void* self, unsigned word);

bool SpeechQuiet() {
    void* const speech = NFS_OBJ(bss_00992230);
    if (speech == nullptr) {
        return true;
    }
    if (((At<unsigned>(speech, 0x28) >> 3) & 1u) != 0u) {
        return false;
    }
    return ::nfs::audio::IsCopSpeechBusy_4bac70(At<unsigned char*>(speech, 0x2c) + 4) != 0;
}
} // namespace

// 70A4B0: native4 void thiscall0/RET0; preserve the held AI across SpeechQuiet.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL Speech_StrategyFlow::Outcome(void* self) {
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (At<void*>(ai, 0x130) == nullptr || At<void*>(ai, 0xdc) == nullptr ||
        !SpeechQuiet()) {
        return;
    }
    static_cast<Speech_StrategyFlow*>(self)->EvaluateOutcome(ai);
}

// Keep both full-width differences and every numeric decision in this operation.
void Speech_StrategyFlow::EvaluateOutcome(void* ai) {
    ::nfs::StoreWord<unsigned>(this, 0x18, At<unsigned>(ai, 0x13c));
    const float level = At<float>(ai, 0x108);
    At<float>(this, 0x20) = level;
    const float zero = NFS_OBJ(sharedFloatZero);
    if (!(static_cast<long double>(At<float>(this, 0x18)) -
              At<float>(this, 0x14) > zero) &&
        !(static_cast<long double>(level) - At<float>(this, 0x1c) > zero)) {
        if ((At<unsigned char>(this, 0x10) & 1u) == 0u) {
            void* const voice = At<void*>(ai, 0xdc);
            Slot<ActionFn>(voice, 0xb4)(voice);
        }
        Slot<StateFn>(this, 0xc)(this, 0x14d);
        return;
    }
    if (!(At<float>(ai, 0x13c) > NFS_OBJ(earlySharedFloatFifty)) &&
        At<unsigned short>(ai, 0x148) != 0u &&
        ((At<unsigned>(ai, 0x54) >> 5) & 1u) != 0u) {
        void* const roadblock = At<void*>(ai, 0x130);
        void* const voice = At<void*>(ai, 0xdc);
        void* const table = *static_cast<void**>(voice);
        const unsigned id = Slot<AnswerFn>(roadblock, 0x68)(roadblock);
        using SameFn = void NFS_THISCALL(void* self, unsigned char differs);
        At<SameFn*>(table, 0xc0)(voice, field_2c != id);
        Slot<StateFn>(this, 0xc)(this, 0x14d);
        return;
    }
    void* const voice = At<void*>(ai, 0xdc);
    void* target;
    if (Slot<ByteFn>(voice, 0x1a0)(voice) != 0) {
        target = ::nfs::audio::SoundAI::FindClosestCop(ai, 0, 0);
    } else {
        target = At<void*>(ai, 0xdc);
    }
    Slot<ActionFn>(target, 0xb8)(target);
    Slot<StateFn>(this, 0xc)(this, 0x14d);
}

// 71A4B0: native4 void thiscall0/RET0. Scratch has normal-path cleanup only.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL Speech_StrategyFlow::SoloCheck(void* self) {
    auto* const flow = static_cast<Speech_StrategyFlow*>(self);
    unsigned char* const speech =
        *reinterpret_cast<unsigned char* const*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    At<unsigned>(self, 0x14) = At<unsigned>(speech, 0x13c);
    At<unsigned>(self, 0x1c) = At<unsigned>(speech, 0x108);
    if (At<int>(speech, 0x1d4) == 2 || At<int>(speech, 0x138) != 2) {
        Slot<StateFn>(self, 0xc)(self, 999);
        return;
    }
    if (At<void*>(speech, 0xdc) == nullptr || ::nfs::audio::CopSpeechFree_7040c0()) {
        return;
    }
    unsigned gathered[5] = {NFS_AT(rdata_008B264C, 0xc), 0u, 0u, 0u, 0u};
    GatherSoloPursuers(speech, &gathered[1]);
    flow->ResolveSoloCheck(speech, gathered);
    ::nfs::shape32::ReleaseWordVector(gathered);
}

void Speech_StrategyFlow::GatherSoloPursuers(unsigned char* speech, void* body) {
    const unsigned first = At<unsigned>(speech, 0x5c);
    unsigned count = 0u;
    if (first != 0u) {
        count = static_cast<unsigned>(
            static_cast<int>(At<unsigned>(speech, 0x60) - first) >> 3);
    }
    using ReserveFn = void NFS_THISCALL(void* self, unsigned count);
    ::nfs::CodeAt<ReserveFn>(0x00712180u)(body, count);
    using PushFn = void NFS_THISCALL(void* self, const void* value);
    for (unsigned char* entry = At<unsigned char*>(speech, 0x5c);
         entry != At<unsigned char*>(speech, 0x60); entry += 8) {
        void* pursuer = At<void*>(entry, 0x4);
        if (Slot<ByteFn>(pursuer, 0x60)(pursuer) != 0) {
            ::nfs::CodeAt<PushFn>(0x00713750u)(body, &pursuer);
        }
    }
}

void Speech_StrategyFlow::ResolveSoloCheck(unsigned char* speech, const unsigned* gathered) {
    const unsigned begin = gathered[2];
    if ((begin != 0u && static_cast<int>(gathered[3] - begin) >> 2 == 1) ||
        At<short>(speech, 0x148) == 0) {
        field_30 = 0x20;
        Slot<StateFn>(this, 0xc)(this, 4);
        return;
    }
    PublishSoloSpeech(speech);
}

void Speech_StrategyFlow::PublishSoloSpeech(unsigned char* speech) {
    void* const target = At<void*>(speech, 0x130);
    field_2c = Slot<AnswerFn>(target, 0x68)(target);
    const unsigned words = At<unsigned>(speech, 0xec);
    if (At<short>(speech, 0x148) > 1 && words != 0u &&
        static_cast<unsigned>(
            static_cast<int>(At<unsigned>(speech, 0xf0) - words) >> 2) > 1u) {
        void* const speaker = At<void*>(speech, 0xdc);
        if (Slot<ByteFn>(speaker, 0x60)(speaker) != 0) {
            void* const again = At<void*>(speech, 0xdc);
            Slot<WordFn>(again, 0xa0)(again, field_2c);
            At<unsigned>(this, 0x10) &= ~1u;
        }
    } else {
        void* const speaker = At<void*>(speech, 0xdc);
        void* const second = At<void*>(speech, 0xe0);
        if (Slot<ByteFn>(speaker, 0x1a0)(speaker) != 0 &&
            Slot<ByteFn>(second, 0x60)(second) != 0) {
            void* const again = At<void*>(speech, 0xe0);
            Slot<WordFn>(again, 0x90)(again, 1u);
        } else {
            void* const firstSpeaker = At<void*>(speech, 0xdc);
            if (Slot<ByteFn>(firstSpeaker, 0x60)(firstSpeaker) != 0) {
                const unsigned word = field_2c;
                void* const again = At<void*>(speech, 0xdc);
                Slot<WordFn>(again, 0x90)(again, word);
            }
        }
        At<unsigned>(this, 0x10) |= 1u;
    }
    At<unsigned>(this, 0x14) = At<unsigned>(speech, 0x13c);
    Slot<StateFn>(this, 0xc)(this, 0x14d);
}
} // namespace nfs::audio

NFS_BIND_CODE(0x0070a4b0, nfs::audio::Speech_StrategyFlow::Outcome);
NFS_DIAGNOSTIC_CODE(0x0070a4b0, nfs::audio::Speech_StrategyFlow::Outcome);
NFS_BIND_CODE(0x0071a4b0, nfs::audio::Speech_StrategyFlow::SoloCheck);
NFS_DIAGNOSTIC_CODE(0x0071a4b0, nfs::audio::Speech_StrategyFlow::SoloCheck);
