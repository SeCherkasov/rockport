#include "game/net/sessions/online_manager_storage.h"
#include "game/race/status/race_publication.h"
#include "game/sim/bound_interface_registry.h"
#include "game/math/vectors/vector_constants.h"
#include "game/frontend/language/language_services.h"
#include "game/race/parameters/race_parameters.h"
#include "game/sim/clock.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/race/racers/racer_info.h"
#include "game/race/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
}  // namespace nfs::attrib
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);
}  // namespace nfs::stl

namespace nfs::frontend {
long double NFS_THISCALL RemainingTime_5fe090(void* self);
}  // namespace nfs::frontend
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str

// GRacerInfo, zGameplay.obj.

namespace nfs::race {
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

// Vehicle interfaces are found in the keyed simulable registry.
using RacerFindFn = void* NFS_THISCALL(void* list, unsigned id);

inline void* RacerFace(void* self) {
    const unsigned key = At<unsigned>(self, 0x0);
    if (key == 0u) {
        return nullptr;
    }
    unsigned char* const begin = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
    void* const node = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        begin, begin + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, key);
    if (node == nullptr) {
        return nullptr;
    }
    void* const object = At<void*>(node, 0x4);
    if (object == nullptr) {
        return nullptr;
    }
    return ::nfs::Named<RacerFindFn>(&::nfs::stl::SortedFindValue8)(At<void*>(object, 0x4),
                                                   CodeAddress(0x004040e0u));
}

}  // namespace

// Original entry: 0x005E9240.
using StopVehicleFn = void NFS_THISCALL(void* self, int value);

void RacerInfo::ForceStop() {
    void* const face = RacerFace(this);
    if (face != nullptr) {
        Slot<StopVehicleFn>(face, 0x6c)(face, 1);
    }
}

namespace {
using GetObjectFn = void* NFS_THISCALL(void* self);
using GetScalarFn = long double NFS_THISCALL(void* self);
using WriteVectorFn = void NFS_THISCALL(void* self, void* out);
using FindInterfaceFn = void* NFS_THISCALL(void* list, unsigned id);

void ClearVector(unsigned char* at, unsigned offset) {
    At<unsigned>(at, offset + 0x0) = ::nfs::math::vectorConstants.ZeroVectorBits(0);
    At<unsigned>(at, offset + 0x4) = ::nfs::math::vectorConstants.ZeroVectorBits(1);
    At<unsigned>(at, offset + 0x8) = ::nfs::math::vectorConstants.ZeroVectorBits(2);
}

}  // namespace

// Original entry: 0x00600540. Keep position vectors as words, including NaNs.
void RacerInfo::SaveStartPosition() {
    auto* const at = reinterpret_cast<unsigned char*>(this);
    unk_17c = 0.0f;
    savedSpeed = 0.0f;
    ClearVector(at, 0x170);
    ClearVector(at, 0x180);
    const unsigned handle = racerHandle;
    if (handle == 0u) {
        return;
    }
    unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
    void* const pair = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
        first, first + static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count) * 8u, handle);
    if (pair == nullptr) {
        return;
    }
    void* const object = At<void*>(pair, 0x4);
    if (object == nullptr) {
        return;
    }
    void* const body = Slot<GetObjectFn>(object, 0x54)(object);
    if (body != nullptr) {
        void* const position = Slot<GetObjectFn>(body, 0x20)(body);
        savedPosition[0] = At<unsigned>(position, 0x0);
        savedPosition[1] = At<unsigned>(position, 0x4);
        savedPosition[2] = At<unsigned>(position, 0x8);
        savedSpeed =
            static_cast<float>(Slot<GetScalarFn>(body, 0x2c)(body));
        Slot<WriteVectorFn>(body, 0x34)(body, at + 0x180);
        if (savedSpeed == NFS_OBJ(sharedFloatZero)) {
            void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
            savedSpeed = static_cast<float>(
                static_cast<long double>(reinterpret_cast<const ::nfs::race::RaceParameters*>(At<void*>(race, 0x1968))->Read<float>(0x3a0e4b19u)));
        }
    }
    void* const face = ::nfs::Named<FindInterfaceFn>(&::nfs::stl::SortedFindValue8)(
        At<void*>(object, 0x4), CodeAddress(0x004037e0u));
    if (face != nullptr) {
        unk_17c =
            static_cast<float>(Slot<GetScalarFn>(face, 0x4)(face));
    }
}

// Original entry: 0x00600730.
bool RacerInfo::ChooseBossName(RacerInfo* racer) {
    using BinFn = int NFS_THISCALL(void* bin);
    using FormatFn = int(char* out, unsigned room, const char* format, ...);
    using HashFn = unsigned(const char* text);

    void* game = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    if (game == nullptr || At<int>(game, 0x1964u) != 2) {
        return false;
    }
    void* record = At<void*>(game, 0x1968u);
    if (record == nullptr ||
        static_cast<unsigned char>(reinterpret_cast<const ::nfs::race::RaceParameters*>(record)->ReadFlag(0xff5ee5d6u, 5u)) == 0u) {
        return false;
    }
    const int bin = ::nfs::CodeAt<BinFn>(0x005dcea0u)(
        At<void*>(Global<void*>(::nfs::race::PublishedRaceStatus::Address()), 0x196cu));
    char text[0x20];
    ::nfs::CodeAt<FormatFn>(0x004647e0u)(
        text, 0x20u, reinterpret_cast<const char*>(NFS_AT(rdata_008A3BD0)), bin);
    const unsigned hash = ::nfs::Named<HashFn>(&::nfs::str::Hash)(text);
    racer->displayName = ::nfs::frontend::FindOrFallback(hash);
    return true;
}

namespace {
// 0x00735620 answers in al (`mov al,..` / `mov eax,1`).
using PendingFn = bool NFS_THISCALL(void* self);
// 0x005FE090 and 0x005FCD20 leave their answer in st(0).
using TimeLeftFn = long double NFS_THISCALL(void* status);

constexpr auto kPending = NFS_DATA_LOCATION(onlineManagerStorage);
constexpr auto kStatus = [] { return ::nfs::race::PublishedRaceStatus::Address(); };

}  // namespace

// Original entry: 0x00602200. Timer restart takes a fresh clock sample for
// each original call; combining them would change elapsed-time accounting.
void RacerInfo::StartLap(int lap) {

    lapIndex = lap - 1;
    checkpointIndex = 0;
    if (::nfs::CodeAt<PendingFn>(0x00735620u)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPending))) &&
        lapIndex == 0) {
        lapTimer.accumulated = static_cast<float>(
            ::nfs::Named<TimeLeftFn>(&::nfs::frontend::RemainingTime_5fe090)(Global<void*>(NFS_LOCATION_ADDRESS(kStatus))));
    } else {
        lapTimer.accumulated = 0.0f;
    }
    lapTimer.startedAt =
        static_cast<float>(::nfs::sim::SimulationClock::ElapsedSeconds());
    if (lapTimer.running != 0) {
        lapTimer.accumulated = static_cast<float>(
            ::nfs::sim::SimulationClock::ElapsedSeconds() -
            lapTimer.startedAt + lapTimer.accumulated);
    }
    lapTimer.startedAt =
        static_cast<float>(::nfs::sim::SimulationClock::ElapsedSeconds());
    lapTimer.running = 1;
    StartCheckpoint(0);
}

// Original entry: 0x006032A0. The volatile seed preserves the original
// single-precision store before the countdown branch.
void RacerInfo::StartRace() {

    volatile float start;
    void* const parameters = At<void*>(Global<void*>(NFS_LOCATION_ADDRESS(kStatus)), 0x1968);
    if (parameters != nullptr) {
        start = static_cast<float>(
            static_cast<long double>(reinterpret_cast<const ::nfs::race::RaceParameters*>(parameters)->Read<float>(0x839602abu)));
    } else {
        start = 0.0f;
    }
    if (::nfs::CodeAt<PendingFn>(0x00735620u)(
            reinterpret_cast<void*>(NFS_LOCATION_ADDRESS(kPending)))) {
        raceTimer.accumulated = static_cast<float>(
            ::nfs::Named<TimeLeftFn>(&::nfs::frontend::RemainingTime_5fe090)(Global<void*>(NFS_LOCATION_ADDRESS(kStatus))));
    } else {
        raceTimer.accumulated = start;
    }
    raceTimer.startedAt =
        static_cast<float>(::nfs::sim::SimulationClock::ElapsedSeconds());
    if (raceTimer.running != 0) {
        raceTimer.accumulated = static_cast<float>(
            ::nfs::sim::SimulationClock::ElapsedSeconds() -
            raceTimer.startedAt + raceTimer.accumulated);
    }
    raceTimer.startedAt =
        static_cast<float>(::nfs::sim::SimulationClock::ElapsedSeconds());
    raceTimer.running = 1;
    StartLap(1);
}

void* RacerInfo::ResolveVehicle() {
    const unsigned key = racerHandle;
    if (key == 0) {
        return nullptr;
    }
    unsigned char* const first = reinterpret_cast<unsigned char*>(::nfs::sim::BoundInterfaceRegistry().data);
    const unsigned count = static_cast<unsigned>(::nfs::sim::BoundInterfaceRegistry().count);
    void* const hit = ::nfs::stl::FindPairByKey_5d51f0(
        first, first + count * 8u, key);
    if (hit == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<void*>(At<unsigned>(hit, 0x4));
}
}  // namespace nfs::race
