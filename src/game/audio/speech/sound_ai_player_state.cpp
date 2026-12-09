#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/ai/pursuit/pursuit_disable_gate.h"
#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/race/database/race_database.h"
#include "game/audio/speech/pursuit_speech_flow.h"
#include "game/attrib/database/database.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/runtime_memory.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/race/parameters/race_parameters.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/audio/legacy/soundai.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/ai/original_data/manager_publication.h"

namespace nfs::sweep04 {
unsigned NFS_THISCALL LookupChained_766130(void* self);
using LookupChained_766130Fn = unsigned NFS_THISCALL(void* self);
}  // namespace nfs::sweep04

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL Attrib_Gen_pursuitlevels_ChangeWithDefault(void* self, unsigned collection_key);
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::frontend {
bool NFS_THISCALL SoundAI_GetCustomized(void* , void* source, void* out);
}  // namespace nfs::frontend
namespace nfs::math {
long double RandomScaled(float scale);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl

namespace nfs::audio {
namespace {

struct HeatSpeechStep {
    float threshold;
    unsigned speechId;
};
constexpr int kHeatSpeechStepCount = 4;
using HeatSpeechStepArray = HeatSpeechStep[kHeatSpeechStepCount];
static_assert(sizeof(HeatSpeechStep) == 8);
static_assert(sizeof(HeatSpeechStepArray) == 0x20);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constexpr HeatSpeechStepArray kHeatSpeechSteps = {
    {2.0f, 1}, {3.0f, 2}, {4.0f, 4}, {5.0f, 8},
};
#endif

const HeatSpeechStepArray& HeatSpeechSteps() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return *reinterpret_cast<const HeatSpeechStepArray*>(0x008B0E80u);
#else
    return kHeatSpeechSteps;
#endif
}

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

using ObjectFn = void* NFS_THISCALL(void* self);
using WideFn = long double NFS_THISCALL(void* self);
using TestFn = bool NFS_THISCALL(void* self);
using PlainFn = void NFS_THISCALL(void* self);
using SayFn = void NFS_THISCALL(void* self, unsigned id);
using FindFn = void* NFS_THISCALL(void* list, unsigned type);

using ActiveKindFn = unsigned NFS_THISCALL(void* self, int kind);

using CustomizeFn = bool NFS_THISCALL(void* self, void* vehicle, void* block);
using CaptureFn = void NFS_THISCALL(void* self, unsigned key, float value);
using ValueFn = unsigned NFS_THISCALL(void* self, int index);
using RandomFn = long double(float range);
using LevelFn = void NFS_THISCALL(void* self, int level);
using AttributeFn = void* NFS_THISCALL(void* self, unsigned key, unsigned index);
using DefaultFn = void*(unsigned size);

// UTL::COM::Object::_IList::Find (0x005D59F0, thiscall, `ret 0x4`) on the
// interface list at +0x04 of `object`.
void* FindInterface(void* object, unsigned type) {
    return ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(object, 0x4),
                                                   type);
}

// Slot 0x04 of the player: its first interface.
void* FirstInterface(void* player) {
    return Slot<ObjectFn>(player, 0x4)(player);
}

unsigned CollectionKey(void* instance) {
    return ::nfs::attrib::HandleGetCollectionKey(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(instance));
}

long double DrawUnit() {
    return ::nfs::Named<RandomFn>(&::nfs::math::RandomScaled)(1.0f);
}

}  // namespace

// 0x0071D080: void thiscall0, RET0. Synchronize the current player,
// pursuit speech state and music before smoothing the heading.
void NFS_THISCALL SoundAI::SynchronizePlayers(SoundAI* self) {
    void* player = nullptr;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) != 0) {
        player = *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
    }
    // 0x0071D09B: the null player is dereferenced as the original does.
    player = ::nfs::Opaque(player);
    void* const vehicle = FindInterface(FirstInterface(player),
                                     CodeAddress(0x004040e0u));
    void* const heat = FindInterface(FirstInterface(player),
                                  CodeAddress(0x004037e0u));
    self->CountActivePursuitVehicles(vehicle);
    if (heat == nullptr) {
        return;
    }
    self->SynchronizePlayerCustomization(player, vehicle);
    self->SynchronizePlayerMotion(player, vehicle);
    self->SynchronizePlayerHeat(heat);

    self->SynchronizePursuitLevels(heat);
    self->SynchronizePursuitMusic();
    self->SmoothPlayerHeading(player);
}

void SoundAI::CountActivePursuitVehicles(void* vehicle) {
    void* const cops = FindInterface(vehicle, CodeAddress(0x00403700u));
    void* const view = Slot<ObjectFn>(cops, 0x48)(cops);
    At<int>(this, 0x1a8) = ::nfs::Named<::nfs::sweep04::LookupChained_766130Fn>(&::nfs::sweep04::LookupChained_766130)(view);
    const unsigned kind =
        ::nfs::CodeAt<ActiveKindFn>(0x007011e0u)(this, 0);
    At<unsigned>(this, 0x1a4) = kind;
    const int count = At<int>(this, 0x1a8);
    if (count <= 0 || count >= 0x51 || kind == 0) {
        return;
    }
    const bool changed = At<int>(this, 0x1b0) != count;
    At<int>(this, 0x1b0) = count;
    const unsigned last = At<unsigned>(this, 0x1c4);
    At<unsigned>(this, 0x1ac) = kind;
    if (last == kind) {
        return;
    }
    void* const gate = At<void*>(this, 0x130);
    if (gate == nullptr || !Slot<TestFn>(gate, 0x28)(gate) ||
        !changed) {
        return;
    }
    if (At<int>(this, 0x1d4) == 0 && At<int>(this, 0x138) != 1) {
        void* const cop =
            ::nfs::audio::SoundAI::FindClosestCop(this, 1, 1);
        if (cop != nullptr) {
            Slot<PlainFn>(cop, 0x144)(cop);
        }
    }
    At<unsigned>(this, 0x1c4) = kind;
    At<int>(this, 0x1c8) = At<int>(this, 0x1a8);
}

void SoundAI::SynchronizePlayerCustomization(void* player, void* vehicle) {
    void* const own = FirstInterface(player);
    const unsigned wanted =
        CollectionKey(Slot<ObjectFn>(own, 0x44)(own));
    unsigned char* const instance = &At<unsigned char>(this, 0x168);
    if (CollectionKey(instance) != wanted) {
        void* const again = FirstInterface(player);
        const unsigned key =
            CollectionKey(Slot<ObjectFn>(again, 0x44)(again));
        reinterpret_cast<attrib::CollectionHandle*>(instance)->SetCollection(
            attrib::Database::FindCollectionOrDefault(0x4a97ec8fu, key));
    }
    void* const held = At<void*>(this, 0x230);
    if (held != nullptr && At<unsigned>(held, 0x0) != 0) {
        return;
    }
    if (held != nullptr) {
        ::nfs::memory::runtime::Release(held);
    }
    void* const block = ::nfs::memory::runtime::Allocate(8);
    At<void*>(this, 0x230) = block;
    if (!::nfs::Named<CustomizeFn>(&::nfs::frontend::SoundAI_GetCustomized)(this, vehicle, block)) {
        ::nfs::memory::runtime::Release(At<void*>(this, 0x230));
        At<void*>(this, 0x230) = nullptr;
    }
}

void SoundAI::SynchronizePlayerMotion(void* player, void* vehicle) {
    const long double speed =
        Slot<WideFn>(vehicle, 0x90)(vehicle) *
        NFS_OBJ(sharedMilesPerHourPerMetrePerSecond);
    void* const limits = At<void*>(this, 0x184);
    At<float>(this, 0x108) = static_cast<float>(speed);
    if (speed < At<float>(limits, 0x8c) &&
        (At<unsigned>(this, 0x54) & 0x8u) == 0) {
        At<int>(this, 0x214) = NFS_OBJ(publishedWorldClockTicks);
        At<unsigned>(this, 0x54) |= 0x8u;
    } else if (speed >= At<float>(limits, 0x8c)) {
        At<unsigned>(this, 0x54) &= ~0x8u;
        At<int>(this, 0x214) = NFS_OBJ(publishedWorldClockTicks);
    }

    const unsigned* const place = static_cast<const unsigned*>(
        Slot<ObjectFn>(player, 0xc)(player));
    ::nfs::StoreWord<unsigned>(this, 0x10c, place[0]);
    ::nfs::StoreWord<unsigned>(this, 0x110, place[1]);
    ::nfs::StoreWord<unsigned>(this, 0x114, place[2]);
    if (Global<unsigned>(NFS_AT(bss_0091474C, __builtin_offsetof(::nfs::copy::Bss_0091474C, field_0C))) != 0) {
        void* const accessor = reinterpret_cast<void*>(NFS_AT(bss_0091474C));
        ::nfs::CodeAt<CaptureFn>(0x0074b640u)(
            accessor, At<unsigned>(this, 0x114),
            static_cast<float>(static_cast<long double>(
                                   At<float>(this, 0x10c)) *
                               NFS_OBJ(earlySharedFloatNegativeOne)));
        At<unsigned>(this, 0x1f4) =
            ::nfs::CodeAt<ValueFn>(0x0073d810u)(accessor, 1);
    }
}

void SoundAI::AnnounceHeatStep(void* heat, int step) {
    // Only the cop is tested for null (0x0071D420); the two voices are not.
    void* speaker = nullptr;
    bool say = true;
    if (DrawUnit() > NFS_OBJ(sharedFloatHalf)) {
        speaker = At<void*>(this, 0xd8);
    } else {
        void* const cop =
            ::nfs::audio::PursuitSpeechFlow::SelectActive(this, 1, 0);
        if (At<void*>(this, 0xe0) != nullptr &&
            DrawUnit() > NFS_OBJ(sharedFloatHalf)) {
            speaker = At<void*>(this, 0xe0);
        } else if (cop != nullptr) {
            speaker = cop;
        } else {
            say = false;
        }
    }
    if (say) {
        Slot<SayFn>(speaker, 0x24)(speaker, HeatSpeechSteps()[step].speechId);
    }
    if (!(DrawUnit() > NFS_OBJ(sharedFloatHalf))) {
        return;
    }
    int level = 0;
    if (Slot<WideFn>(heat, 0x4)(heat) >= NFS_OBJ(sharedFloat3) &&
        Slot<WideFn>(heat, 0x4)(heat) < NFS_OBJ(earlySharedFloatFour, .four)) {
        level = 1;
    } else if (Slot<WideFn>(heat, 0x4)(heat) >=
               NFS_OBJ(sharedFloatFive)) {
        level = 2;
    }
    if (level != 0) {
        ::nfs::CodeAt<LevelFn>(0x00717820u)(At<void*>(this, 0xd8),
                                                  level);
    }
}

void SoundAI::SynchronizePlayerHeat(void* heat) {
    At<int>(this, 0x104) =
        ::nfs::math::IntegerConversion::ToInt32(Slot<WideFn>(heat, 0x4)(heat));
    if (At<int>(this, 0x138) == 1 ||
        !(At<float>(this, 0x140) > NFS_OBJ(sharedFloatFive)) ||
        !(Slot<WideFn>(heat, 0x4)(heat) > NFS_OBJ(data_009020A0, .field_00))) {
        return;
    }
    // Start at the highest heat threshold (0x0071D376/0x0071D38B).
    const auto& steps = HeatSpeechSteps();
    for (int step = kHeatSpeechStepCount - 1; step >= 0; --step) {
        if (!(NFS_OBJ(data_009020A0, .field_00) < steps[step].threshold)) {
            continue;
        }
        if (!(Slot<WideFn>(heat, 0x4)(heat) >= steps[step].threshold)) {
            continue;
        }
        NFS_OBJ(data_009020A0, .field_00) =
            static_cast<float>(Slot<WideFn>(heat, 0x4)(heat));
        const int mode = At<int>(this, 0x1d4);
        if (mode == 0 || mode == 1) {
            AnnounceHeatStep(heat, step);
        }
        return;
    }
}

void SoundAI::SynchronizePursuitMusic() {
    if (At<unsigned>(this, 0x194) == 0) {
        return;
    }
    void* const pursuit = At<void*>(this, 0x198);
    unsigned flags;
    if (At<float>(pursuit, 0x5c) > NFS_OBJ(sharedFloatZero)) {
        flags = At<unsigned>(this, 0x54) | 0x1u;
    } else {
        flags = At<unsigned>(this, 0x54) & ~0x1u;
    }
    At<unsigned>(this, 0x54) = flags;
    if (At<float>(pursuit, 0x54) > NFS_OBJ(sharedFloatZero)) {
        flags = At<unsigned>(this, 0x54) | 0x2u;
    } else {
        flags = At<unsigned>(this, 0x54) & ~0x2u;
    }
    At<unsigned>(this, 0x54) = flags;
    void* const levels = &At<unsigned char>(this, 0x190);
    void* value = ::nfs::CodeAt<AttributeFn>(0x00454810u)(
        levels, 0x5a318af6u, 0);
    if (value == nullptr) {
        value = ::nfs::Named<DefaultFn>(&::nfs::attrib::DefaultValuePtr)(4);
    }
    if (*static_cast<float*>(value) > NFS_OBJ(sharedFloatZero)) {
        flags = At<unsigned>(this, 0x54) | 0x4u;
    } else {
        flags = At<unsigned>(this, 0x54) & ~0x4u;
    }
    void* const again = At<void*>(this, 0x198);
    At<unsigned>(this, 0x54) = flags;
    At<unsigned>(this, 0x1ec) = At<unsigned>(again, 0x9c);
    if (At<int>(this, 0x1d4) != 2 ||
        (At<unsigned>(this, 0x54) & 0x100u) != 0) {
        return;
    }

    bool dday = false;
    bool pursuit_race = false;
    bool startup = false;
    void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (race != nullptr && At<void*>(race, 0x1960) == nullptr) {
        startup = true;
    } else {
        void* const base = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
        if (base != nullptr &&
            ::nfs::race::RaceDatabase::ReadStartupRace(static_cast<const ::nfs::race::RaceDatabase*>(base)) == nullptr) {
            startup = true;
        }
    }
    void* const music = NFS_OBJ(copManagerPursuitFace);
    if (music == nullptr || Global<unsigned>(::nfs::ai::PursuitDisabledWordAddress()) != 0) {
        return;
    }
    // 0x0071D5E7: `fstp` into a frame slot, read back twice.
    volatile float heat_slot =
        static_cast<float>(Slot<WideFn>(music, 0x38)(music));
    void* const params = At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
    if (params != nullptr) {
        if ((reinterpret_cast<const ::nfs::race::RaceParameters*>(params)->ReadFlag(0x8cb01abfu, 4u) != 0)) {
            dday = true;
        }
        void* const again_params =
            At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x1968);
        if ((reinterpret_cast<const ::nfs::race::RaceParameters*>(again_params)->ReadFlag(0x2b1f54f6u, 7u) != 0)) {
            pursuit_race = true;
        }
    }
    // 0x0071D62C: 0x41 + jne (above zero); 0x0071D63D: 0x5 + jp (below).
    const bool calm = heat_slot > NFS_OBJ(sharedFloatZero) &&
                      heat_slot < NFS_OBJ(sharedFloat20) &&
                      !pursuit_race && !startup;
    using IntAttributeFn = const int* NFS_THISCALL(void* instance);
    using ByteAttributeFn = const signed char* NFS_THISCALL(void* instance);
    bool raise;
    if (At<int>(this, 0x150) <
            *::nfs::CodeAt<IntAttributeFn>(0x006fea00u)(levels) &&
        At<int>(this, 0x14c) <
            *::nfs::CodeAt<ByteAttributeFn>(0x006fea40u)(levels)) {
        raise = calm;
    } else {
        raise = startup || calm;
    }
    if (raise && !dday) {
        const bool high = ::nfs::CodeAt<TestFn>(0x00701510u)(this);
        ::nfs::CodeAt<LevelFn>(0x00717560u)(At<void*>(this, 0xd8),
                                                  high ? 2 : 1);
    }
}

void SoundAI::SynchronizePursuitLevels(void* heat) {
    void* const wanted = Slot<ObjectFn>(heat, 0x10)(heat);
    if (wanted != nullptr && At<unsigned>(wanted, 0x4) != 0) {
        const unsigned key = CollectionKey(wanted);
        void* const own = &field_190;
        if (CollectionKey(own) != key) {
            ::nfs::attrib::Attrib_Gen_pursuitlevels_ChangeWithDefault(
                own, CollectionKey(wanted));
        }
    }
}

void SoundAI::SmoothPlayerHeading(void* player) {
    void* const face = FirstInterface(player);
    void* const body = Slot<ObjectFn>(face, 0x54)(face);
    const float* const facing =
        static_cast<const float*>(Slot<ObjectFn>(body, 0x24)(body));
    float unit[3];
    ::nfs::Named<::nfs::math::NormaliseIntoGatedFn>(&::nfs::math::NormaliseIntoGated)(facing, unit);
    field_124 = static_cast<float>(
        static_cast<long double>(unit[0]) * NFS_OBJ(earlySharedFloat0p1) +
        static_cast<long double>(field_124) *
            NFS_OBJ(sharedFloat0p9));
    field_128 = static_cast<float>(
        static_cast<long double>(unit[1]) * NFS_OBJ(earlySharedFloat0p1) +
        static_cast<long double>(field_128) *
            NFS_OBJ(sharedFloat0p9));
    field_12c = static_cast<float>(
        static_cast<long double>(unit[2]) * NFS_OBJ(earlySharedFloat0p1) +
        static_cast<long double>(field_12c) *
            NFS_OBJ(sharedFloat0p9));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0071d080, nfs::audio::SoundAI::SynchronizePlayers);
NFS_DIAGNOSTIC_CODE(0x0071d080, nfs::audio::SoundAI::SynchronizePlayers);
