#include "core/original_data/shared/shared_numeric_constants.h"
#pragma once

#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/audio/controllers/sound_ai_collision.h"
#include "game/sim/registered_interface.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double LengthOf_410180(const float* v);
using LengthOf_410180Fn = long double(const float* v);
}  // namespace nfs::math
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);
}  // namespace nfs::stl

namespace nfs::math {
float Clamp_401d70(float value, float low, float high);
using Clamp_401d70Fn = float (float value, float low, float high);
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib
namespace nfs::audio {
void NFS_THISCALL Speech_Observer_Observe(void* self, int key, int extra, float value);
void ReleaseVectorTable_70e570();
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep03 {
void NFS_THISCALL Speech_RoadblockFlow_NailedSomethingInRB(void* self, unsigned extra);
}  // namespace nfs::sweep03
namespace nfs::sweep28 {
bool NFS_THISCALL BeginIfIdle_7007b0(void* self);
void NFS_THISCALL NotifyOthers_708470(void* self, void* source);
}  // namespace nfs::sweep28



// The sound AI's answer to a collision event: vtable 0x008B24A8 slot 0 of
// the speech subobject that sits 0x48 bytes into the sound AI (its other
// half, SoundAI at this-0x48, is what GetRoadblock 0x00704E00,
// GetRandomActiveCop 0x007153B0 and FindClosestCop 0x00708390 take).

namespace nfs::audio {
namespace sound_ai_collision_detail {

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

// Constants of the body, all read from .rdata by the original.
constexpr unsigned kZero = ::nfs::copy::at::sharedFloatZero;         // 0.0f
constexpr unsigned kOne = ::nfs::copy::at::sharedUnitAndBaseInterface;          // 1.0f
constexpr unsigned kMphToMetres = ::nfs::copy::at::sharedMetresPerSecondPerMilePerHour;  // 0.44703f
constexpr unsigned kSeventy = ::nfs::copy::at::sharedFloat0p7;      // 0.7f
constexpr unsigned kLessSeventy = ::nfs::copy::at::sharedFloatNegative0p7;  // -0.7f
constexpr unsigned kThreeQuarters = ::nfs::copy::at::sharedFloatThreeQuarters;  // 0.75f
constexpr unsigned kLessThreeQuarters = ::nfs::copy::at::sharedFloatNegative0p75;  // -0.75f
constexpr unsigned kFifteen = ::nfs::copy::at::sharedFloat0p15;      // 0.15f
constexpr unsigned kHalf = ::nfs::copy::at::sharedFloatHalf;         // 0.5f
constexpr unsigned kChance = ::nfs::copy::at::rdata_008B1D84;       // 0.67f

// 0x00452940, Attrib::Private::GetLength: thiscall, `ret`, the word at +2.
using TuningLengthFn = unsigned NFS_THISCALL(void* self);
// 0x006269B0, Attrib::DefaultDataArea: cdecl, one word, answers 0x009205E0.
using DefaultTuningFn = float*(unsigned size);

// The speed share of the event (0x0071BAF2..0x0071BB9D, and once more
// 0x0071BBB4..0x0071BC5D): the closing speed +0x5C plus +0x6C, rounded
// (fstp), against the two entries of the tuning array at [this+0x13C]+8
// and +0xC, each times 0.44703; the low end rounded (fstp), the high end
// kept wide; the quotient rounded in place (fst) but compared wide against
// 1.0, the rounded one against 0.0.
__attribute__((always_inline)) inline float CollisionSpeedShare(
    unsigned char* at, void* event) {
    volatile float speed = static_cast<long double>(At<float>(event, 0x5c)) +
                           At<float>(event, 0x6c);
    unsigned char* tuning = At<unsigned char*>(at, 0x13c);
    const float* low =
        ::nfs::CodeAt<TuningLengthFn>(0x00452940u)(tuning) > 0u
            ? reinterpret_cast<const float*>(tuning + 0x8)
            : ::nfs::CodeAt<DefaultTuningFn>(0x006269b0u)(4u);
    volatile float lowEnd =
        static_cast<long double>(*low) * Global<const float>(NFS_AT(sharedMetresPerSecondPerMilePerHour));
    tuning = At<unsigned char*>(at, 0x13c);
    const float* high =
        ::nfs::CodeAt<TuningLengthFn>(0x00452940u)(tuning) > 1u
            ? reinterpret_cast<const float*>(tuning + 0xc)
            : ::nfs::CodeAt<DefaultTuningFn>(0x006269b0u)(4u);
    const long double highEnd =
        static_cast<long double>(*high) * Global<const float>(NFS_AT(sharedMetresPerSecondPerMilePerHour));
    const float lowRounded = lowEnd;
    const long double share =
        (static_cast<long double>(speed) - lowRounded) /
        (highEnd - lowRounded);
    volatile float rounded = share;
    if (!(share < Global<const float>(NFS_AT(sharedUnitAndBaseInterface)))) {
        return Global<const float>(NFS_AT(sharedUnitAndBaseInterface));
    }
    const float value = rounded;
    if (Global<const float>(NFS_AT(sharedFloatZero)) > value) {
        return 0.0f;
    }
    return value;
}

// Accepted signatures from the replaced controller; provider bodies are unchanged.
// 0x005D51F0, UTL::Collections::_KeyedNode::Search: cdecl, three words.
using KeyedSearchFn = void*(void* first, void* last, unsigned key);
// 0x004CCA50: thiscall, `ret 0x4`, a lookup by key in the list at this.
using KnownVehicleLookupFn = void* NFS_THISCALL(void* self, unsigned key);
// 0x005D59F0, UTL::COM::Object::_IList::Find: thiscall, `ret 0x4`.
using InterfaceLookupFn = void* NFS_THISCALL(void* list, unsigned id);
// 0x0040E040 / 0x0040E3B0: thiscall, `ret 0x4`; the interface found in
// the object's list goes to *out, the answer is `setne al`.
using FetchInterfaceFn = bool NFS_THISCALL(void* self, void** out);
// 0x007131C0, Speech::Observer::Observe: thiscall, `ret 0xc`.
using ObserveSpeechFn = void NFS_THISCALL(void* self, int key, int extra,
                                          float value);
// 0x00401D70, UMath::Clamp: cdecl, three words, answer in st(0). The first
// word is pushed as the dword the attribute holds (0x0071BF02).
using ClampTuningBitsFn = float(unsigned value, float low, float high);
using ClampValueFn = float(float value, float low, float high);
// 0x00410180 / 0x00410000: cdecl, one word, tail jump into 0x005C5E80;
// the answer on the register stack, read wide at 0x0071C2D9.
using VectorLengthFn = long double(const float* vector);
// 0x00708470: thiscall, `ret 0x4`.
using NotifyActorsFn = void NFS_THISCALL(void* self, void* source);
// 0x007153B0 (GetRandomActiveCop) and 0x00708390 (FindClosestCop):
// thiscall, `ret 0x8`.
using SelectCopFn = void* NFS_THISCALL(void* self, int first, int second);
// 0x007007B0: thiscall, `ret`, answer in al.
using BeginFlowFn = bool NFS_THISCALL(void* self);
// 0x0070E570, Speech::Manager::ClearPlayback: cdecl, no words, ecx unread.
using ClearPlaybackFn = void();
// 0x00704E00, SoundAI::GetRoadblock: thiscall, `ret`.
using RoadblockFn = void* NFS_THISCALL(void* self);
// 0x00401F50, UTL::COM::ComparePtr: cdecl, two words.
// 0x00700B50, Speech::RoadblockFlow::NailedSomethingInRB: thiscall,
// `ret 0x4`.
using RoadblockImpactFn = void NFS_THISCALL(void* self, unsigned what);
// 0x00452430, Attrib::Instance::GetCollection: thiscall, `ret`.
using CollectionKeyFn = unsigned NFS_THISCALL(void* self);
// 0x00425200: cdecl, one word.
using PlayerFn = void*(int index);
// 0x006FE870: thiscall, `ret 0x4`, the address of a tuning entry.
using TuningEntryFn = const float* NFS_THISCALL(void* self, unsigned index);
// 0x0045DA70, bRandom: cdecl, one word, answer wide in st(0).
using RandomFn = long double(float range);
// 0x00407CC0 (smackable constructor, `ret 0x4`), 0x00407D30 (`ret`, the
// address of the attribute 0x6DB7D192), 0x0045A430 (~Instance, `ret`).
using BindSmackableFn = void* NFS_THISCALL(
    ::nfs::attrib::CollectionHandle* self, const void* source);
using SmackablePointsFn = int* NFS_THISCALL(
    ::nfs::attrib::CollectionHandle* self);
using ReleaseSmackableFn = void NFS_THISCALL(
    ::nfs::attrib::CollectionHandle* self);

// Table slots, thiscall; the arity of each is read from the stack balance
// around its call.
using ActionFn = void NFS_THISCALL(void* self);
using PredicateFn = bool NFS_THISCALL(void* self);
using IntegerFn = int NFS_THISCALL(void* self);
using WordFn = unsigned NFS_THISCALL(void* self);
using ObjectFn = void* NFS_THISCALL(void* self);
using WordPointerFn = unsigned* NFS_THISCALL(void* self);
using WideValueFn = long double NFS_THISCALL(void* self);
using VectorFn = void NFS_THISCALL(void* self, float* out);
using ImpactLevelFn = void NFS_THISCALL(void* self, int level);
using MatchRoadblockFn = void* NFS_THISCALL(void* self, unsigned id);

}  // namespace sound_ai_collision_detail
}  // namespace nfs::audio
