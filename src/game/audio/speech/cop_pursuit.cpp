#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/legacy/soundai.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/nis/eaxcop.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
int DropReferences_709d80(void* target);
}  // namespace nfs::attrib
namespace nfs::audio {
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::sweep28 {
void NFS_THISCALL NotifyOthers_708470(void* self, void* source);
}  // namespace nfs::sweep28



// SetPursuit, zSpeech.obj.

namespace nfs::nis {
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
using FlagFn = void NFS_THISCALL(void* self, unsigned value);
using AnswerFn = unsigned NFS_THISCALL(void* self);
using ObjectFn = void* NFS_THISCALL(void* self);
using ByteFn = unsigned char NFS_THISCALL(void* self);

__attribute__((naked, noipa)) unsigned char NFS_THISCALL CopSpeechDefaultReply(const EAXCop*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) unsigned char NFS_THISCALL AlternateCopSpeechDefaultReply(const EAXCop*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

// The copied speech tables use byte-only reads and writes. The upper
// three bytes of EAX are outside the field and remain as supplied.
template <std::size_t Field>
__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadCopSpeechFlag(const EAXCop*) {
    asm volatile("movb %c0(%%ecx),%%al\n\tret"
                 :: "i"(Field) : "eax", "memory");
}

template <std::size_t Field>
__attribute__((naked, noipa))
void NFS_THISCALL WriteCopSpeechFlag(EAXCop*, unsigned char) {
    asm volatile("movb 4(%%esp),%%al\n\tmovb %%al,%c0(%%ecx)\n\tret $4"
                 :: "i"(Field) : "eax", "memory");
}

// AnnouncePursuitExit consumes and resets this count. INC also preserves the incoming carry.
__attribute__((naked, noipa)) void NFS_THISCALL IncrementPursuitReportCount(EAXCop*) {
    asm volatile("incl %c0(%%ecx)\n\tret"
                 :: "i"(offsetof(EAXCop, field_48)) : "cc", "memory");
}

// 0x0045DA70, bRandom: cdecl, the answer left in st(0) at full width.
using RandomFn = long double(float range);

// The seconds since `stamp`: the tick at 0x00925AE8 less the stamp, taken
// as a signed count and scaled by 0x00890984 without rounding, as the
// original's `fild`/`fmul` leaves it for what follows.
long double SecondsSince(unsigned stamp) {
    const int ticks = static_cast<int>(Global<unsigned>(NFS_AT(publishedWorldClockTicks)) - stamp);
    return static_cast<long double>(ticks) * NFS_OBJ(sharedQuarterMillisecond);
}

// The sound AI.
void* SoundAi() {
    return Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

// A draw of bRandom(1) above 0x008B0E70. `test ah,0x41` with `jne` sends
// the unordered draw with the lower ones.
bool DrawAbove() {
    return ::nfs::Named<RandomFn>(&::nfs::math::RandomScaled)(1.0f) >
           NFS_OBJ(sharedFloatHalf);
}

}  // namespace

// Whole 0x00709FE0: publish the byte, hold the sound AI once, then select
// entry or exit speech. EAXCop is the existing table/layout owner.
__attribute__((noipa, force_align_arg_pointer))
void NFS_THISCALL EAXCop::SetPursuit(EAXCop* self, unsigned char on) {
    auto* const cop = self;
    if (cop->field_35 == on) {
        return;
    }
    cop->field_35 = on;
    void* const ai = SoundAi();
    if (ai == nullptr) {
        return;
    }
    if (on != 0) {
        self->AnnouncePursuitEntry(ai);
        return;
    }
    self->AnnouncePursuitExit(ai);
}

__attribute__((noipa, force_align_arg_pointer))
void EAXCop::AnnouncePursuitEntry(void* ai) {
    void* const self = this;
    auto* const cop = this;

    const unsigned state = At<unsigned>(ai, 0x138);
    if (state != 0x29au && state != 2u) {
        return;
    }
    if (cop->field_36 != 0) {
        Slot<PlainFn>(self, DrawAbove() ? 0x140 : 0xd8)(self);
        return;
    }
    if (state != 2u || At<unsigned>(ai, 0x1d4) == 2u) {
        return;
    }
    void* const roadblock =
        ::nfs::Named<ObjectFn>(&::nfs::audio::GetRoadblock_704e00)(ai);
    if (roadblock == nullptr) {
        return;
    }
    void* const table = *static_cast<void**>(roadblock);
    const unsigned id = Slot<AnswerFn>(self, 0x28)(self);
    using BlocksFn = unsigned NFS_THISCALL(void* self, unsigned id);
    if (At<BlocksFn*>(table, 0x58)(roadblock, id) != 0u) {
        return;
    }
    Slot<PlainFn>(self, DrawAbove() ? 0x9c : 0xf4)(self);
    return;
}

__attribute__((noipa, force_align_arg_pointer))
void EAXCop::AnnouncePursuitExit(void* ai) {
    void* const self = this;
    auto* const cop = this;

    if (SecondsSince(cop->field_58) <
        NFS_OBJ(earlySharedFloatTwo)) {
        return;
    }
    using DropFn = int(void* target);
    ::nfs::Named<DropFn>(&::nfs::attrib::DropReferences_709d80)(self);
    if (cop->field_3c == 0 &&
        cop->field_3d == 0) {
        return;
    }
    cop->field_58 = Global<unsigned>(NFS_AT(publishedWorldClockTicks));
    if (cop->field_48 >= 2) {
        Slot<PlainFn>(self, 0x110)(self);
        cop->field_48 = 0;
    } else {
        if (Slot<ByteFn>(self, 0x1a0)(self) != 0) {
            Slot<PlainFn>(self, 0x104)(self);
            return;
        }
        if (cop->field_34 != 0) {
            void* const cop =
                ::nfs::audio::SoundAI::FindClosestCop(ai, 1, 1);
            if (cop == nullptr) {
                Slot<FlagFn>(self, 0x100)(self, 0u);
                return;
            }
            void* const table = *static_cast<void**>(cop);
            const unsigned ours = Slot<AnswerFn>(self, 0x30)(self);
            const unsigned theirs = Slot<AnswerFn>(cop, 0x30)(cop);
            At<FlagFn*>(table, 0x100)(cop, theirs != ours ? 1u : 0u);
            return;
        }
        if (At<float>(self, 0x30) <
            At<float>(At<void*>(ai, 0x184), 0x9c)) {
            Slot<PlainFn>(self, 0x10c)(self);
            return;
        }
        Slot<PlainFn>(self, 0x108)(self);
    }
    const unsigned phase = At<unsigned>(ai, 0x1d4);
    if (phase == 0u || phase == 1u) {
        using NotifyFn = void NFS_THISCALL(void* self, void* source);
        ::nfs::Named<NotifyFn>(&::nfs::sweep28::NotifyOthers_708470)(ai, self);
    }
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x00709fe0, nfs::nis::EAXCop::SetPursuit);
NFS_DIAGNOSTIC_CODE(0x00709fe0, nfs::nis::EAXCop::SetPursuit);

NFS_BIND_CODE(0x00707a70, nfs::nis::CopSpeechDefaultReply);
NFS_DIAGNOSTIC_CODE(0x00707a70, nfs::nis::CopSpeechDefaultReply);

NFS_BIND_CODE(0x00707b20, nfs::nis::IncrementPursuitReportCount);
NFS_DIAGNOSTIC_CODE(0x00707b20, nfs::nis::IncrementPursuitReportCount);

NFS_BIND_CODE(0x0070d6b0, nfs::nis::AlternateCopSpeechDefaultReply);
NFS_DIAGNOSTIC_CODE(0x0070d6b0, nfs::nis::AlternateCopSpeechDefaultReply);

NFS_BIND_CODE(0x00707a90, nfs::nis::WriteCopSpeechFlag<offsetof(nfs::nis::EAXCop, field_3c)>);
NFS_DIAGNOSTIC_CODE(0x00707a90, nfs::nis::WriteCopSpeechFlag<offsetof(nfs::nis::EAXCop, field_3c)>);

NFS_BIND_CODE(0x00707aa0, nfs::nis::ReadCopSpeechFlag<offsetof(nfs::nis::EAXCop, field_3c)>);
NFS_DIAGNOSTIC_CODE(0x00707aa0, nfs::nis::ReadCopSpeechFlag<offsetof(nfs::nis::EAXCop, field_3c)>);

NFS_BIND_CODE(0x00707ab0, nfs::nis::WriteCopSpeechFlag<offsetof(nfs::nis::EAXCop, field_3d)>);
NFS_DIAGNOSTIC_CODE(0x00707ab0, nfs::nis::WriteCopSpeechFlag<offsetof(nfs::nis::EAXCop, field_3d)>);

NFS_BIND_CODE(0x00707ac0, nfs::nis::ReadCopSpeechFlag<offsetof(nfs::nis::EAXCop, field_3d)>);
NFS_DIAGNOSTIC_CODE(0x00707ac0, nfs::nis::ReadCopSpeechFlag<offsetof(nfs::nis::EAXCop, field_3d)>);

NFS_BIND_CODE(0x00707be0, nfs::nis::WriteCopSpeechFlag<offsetof(nfs::nis::EAXCop, field_3e)>);
NFS_DIAGNOSTIC_CODE(0x00707be0, nfs::nis::WriteCopSpeechFlag<offsetof(nfs::nis::EAXCop, field_3e)>);
