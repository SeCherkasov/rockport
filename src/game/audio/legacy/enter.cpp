#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/speech/current_sound_ai.h"
#include "game/sim/interface_index_storage.h"
#include "game/audio/legacy/soundai.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
bool NFS_THISCALL IsCopSpeechBusy_4bac70(void* self);;
using IsCopSpeechBusy_4bac70Fn = bool NFS_THISCALL(void* self);;
}  // namespace nfs::audio

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
bool IsVehicleTypeOK_7050d0();
long double NFS_THISCALL ForwardSpeed_70a600(void* self);
unsigned char NFS_THISCALL Assign_713310(void* self, void* cop);
void NFS_THISCALL Remove_7159d0(void* self, unsigned key);
}  // namespace nfs::audio
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::nis {
unsigned NFS_THISCALL EAXDispatch_VehicleDescription(void* self);
}  // namespace nfs::nis
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep28 {
}  // namespace nfs::sweep28



// Enter, Handle, Latch, Leave and others, zSpeech.obj.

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

}  // namespace



namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using PlainFn = void NFS_THISCALL(void* self);

// A reading held to one at 0x0089096C when not below it (mask 0x05,
// `jp`) and to zero when zero at 0x00890968 is above it (mask 0x41).
float Unit(float value) {
    if (!(value < NFS_OBJ(sharedUnitAndBaseInterface, .unity))) {
        return NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    }
    if (NFS_OBJ(sharedFloatZero) > value) {
        return 0.0f;
    }
    return value;
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x0071ABB0, 645 bytes. thiscall, bare `ret`; 0x0071E8A0 calls it. With
// the sound AI (0x00993CC8) counting pursuers at +0x148, the player list of
// 0x0092D87C present and 0x0092D884 set, the player's state (slot +0x08 of
// the object found under 0x00403F90 by 0x005D59F0) yields two readings at
// +0x18 and +0x1C, each held to one at 0x0089096C (mask 0x05, `jp`) and to
// zero from below (mask 0x41).
//
// Bit 2 at +0x4C is raised when the alignment (0x0070A600) is not below
// 0x0089107C, one reading reaches one, the AI's +0x108 is above 0x00894ED8
// and the lesser of the seconds since the AI's +0x220 and its least
// pursuer distance (0x00715B90) is above 0x008B0E5C; the AI's +0x108 and
// the tick then go to 0x00993F48 and 0x00993F44, which also take them once
// on first use. With the bit up, it is dropped when the alignment is below
// 0x0089107C, both readings are below 0x008B0E70 or the lesser time is
// below 0x008B0E5C; otherwise, once one minus +0x98 of the AI's +0x184
// exceeds the AI's +0x108 over 0x00993F48, the closest cop (0x00708390
// with 1, 1) runs slot +0x194 and the bit is dropped.
void NFS_THISCALL Spot_71abb0(void* self) {
    void* const ai = Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
    if (At<short>(ai, 0x148) <= 0 || Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0u) {
        return;
    }
    void* const head = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    if (head == nullptr) {
        return;
    }
    using FirstFn = void* NFS_THISCALL(void* self);
    using FindFn = void* NFS_THISCALL(void* self, unsigned key);
    void* const object = Slot<FirstFn>(head, 0x4)(head);
    void* const found = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(object, 0x4), CodeAddress(0x00403f90u));
    if (found == nullptr) {
        return;
    }
    using AlignmentFn = long double NFS_THISCALL(void* self);
    volatile float alignedSlot =
        ::nfs::Named<AlignmentFn>(&::nfs::audio::ForwardSpeed_70a600)(self);
    const float aligned = alignedSlot;
    using StateFn = void* NFS_THISCALL(void* self);
    const float first =
        Unit(At<float>(Slot<StateFn>(found, 0x8)(found), 0x18));
    const float second =
        Unit(At<float>(Slot<StateFn>(found, 0x8)(found), 0x1c));
    unsigned once = NFS_OBJ(bss_00993F4C);
    if ((once & 1u) == 0u) {
        once |= 1u;
        NFS_OBJ(bss_00993F4C) = once;
        ::nfs::StoreWordAt<unsigned>(NFS_AT(bss_00993F48), At<unsigned>(ai, 0x108));
    }
    const int now = NFS_OBJ(publishedWorldClockTicks);
    if ((once & 2u) == 0u) {
        once |= 2u;
        NFS_OBJ(bss_00993F4C) = once;
        Global<int>(NFS_AT(bss_00993F44)) = now;
    }
    volatile float elapsedSlot =
        static_cast<long double>(now - At<int>(ai, 0x220)) *
        NFS_OBJ(sharedQuarterMillisecond);
    const float elapsed = elapsedSlot;
    using LeastFn = long double NFS_THISCALL(void* self);
    const long double least = ::nfs::CodeAt<LeastFn>(0x00715b90u)(ai);
    const long double nearest = elapsed < least ? elapsed : least;
    const float one = NFS_OBJ(sharedUnitAndBaseInterface, .unity);
    unsigned flags = At<unsigned>(self, 0x4c);
    if ((flags & 2u) == 0u && aligned >= NFS_OBJ(sharedFloat0p7) &&
        (first >= one || second >= one) &&
        At<float>(ai, 0x108) > NFS_OBJ(sharedFloat60) &&
        nearest > NFS_OBJ(sharedFloatFive)) {
        At<unsigned>(self, 0x4c) = flags | 2u;
        ::nfs::StoreWordAt<unsigned>(NFS_AT(bss_00993F48), At<unsigned>(ai, 0x108));
        Global<int>(NFS_AT(bss_00993F44)) = NFS_OBJ(publishedWorldClockTicks);
    }
    flags = At<unsigned>(self, 0x4c);
    if ((flags & 2u) == 0u) {
        return;
    }
    const float floor = NFS_OBJ(sharedFloatHalf);
    if (aligned < NFS_OBJ(sharedFloat0p7) ||
        (first < floor && second < floor) ||
        nearest < NFS_OBJ(sharedFloatFive)) {
        At<unsigned>(self, 0x4c) = flags & ~2u;
        return;
    }
    const long double ratio =
        static_cast<long double>(At<float>(ai, 0x108)) /
        NFS_OBJ(bss_00993F48);
    const long double rest =
        static_cast<long double>(one) -
        At<float>(At<void*>(ai, 0x184), 0x98);
    if (!(rest > ratio)) {
        return;
    }
    void* const cop = ::nfs::audio::SoundAI::FindClosestCop(ai, 1, 1);
    if (cop == nullptr) {
        return;
    }
    Slot<PlainFn>(cop, 0x194)(cop);
    At<unsigned>(self, 0x4c) &= ~2u;
}
// ---------------------------------------------------------------------------
// 0x0071B940, 75 bytes. thiscall, `ret 0x4`; called from 0x007200C0. The
// map at +0x58 is asked for the message's +0x10 (0x004CCA50); with nothing
// found, nothing. A kind (+0x14) of 1 or of 3..6 hands the found object
// its slot +0x64 with 0; any other kind goes to 0x007159D0 with +0x10.
void NFS_THISCALL Route_71b940(void* self, const void* message) {
    using FindFn = void* NFS_THISCALL(void* map, unsigned key);
    const unsigned key = At<unsigned>(const_cast<void*>(message), 0x10);
    void* const found = ::nfs::CodeAt<FindFn>(0x004cca50u)(
        static_cast<unsigned char*>(self) + 0x58, key);
    if (found == nullptr) {
        return;
    }
    const int kind = At<int>(const_cast<void*>(message), 0x14);
    if (kind == 1 || (kind > 2 && kind <= 6)) {
        using WordSlotFn = void NFS_THISCALL(void* self, unsigned word);
        Slot<WordSlotFn>(found, 0x64)(found, 0u);
        return;
    }
    using HandleFn = void NFS_THISCALL(void* self, unsigned key);
    ::nfs::Named<HandleFn>(&::nfs::audio::Remove_7159d0)(
        self, At<unsigned>(const_cast<void*>(message), 0x10));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071abb0, nfs::audio::Spot_71abb0);
NFS_DIAGNOSTIC_CODE(0x0071abb0, nfs::audio::Spot_71abb0);
NFS_BIND_CODE(0x0071b940, nfs::audio::Route_71b940);
NFS_DIAGNOSTIC_CODE(0x0071b940, nfs::audio::Route_71b940);
