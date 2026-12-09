#include "game/net/sessions/online_manager_storage.h"
#include "game/time/published_clock_ticks.h"
#include "game/race/status/race_publication.h"
#include "game/sim/bound_interface_registry.h"
#include "game/lua/bindings/race_participant_readiness.h"
#include "game/race/status/race_status.h"
#include "game/sim/interface_registry.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned);
unsigned NFS_THISCALL Pending_735620(void*);
}
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
}

namespace nfs::lua {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
template<class F> F* Method(void* object, unsigned offset) {
    return Field<F*>(Field<void*>(object, 0), offset);
}
race::RaceStatus* CurrentRace() {
    return Global<race::RaceStatus*>(::nfs::race::PublishedRaceStatus::Address());
}
int Signed(unsigned bits) { return __builtin_bit_cast(int, bits); }
using SetPlayerStaging = void NFS_THISCALL(void*, unsigned);
using PlayerHasFinished = int NFS_THISCALL(void*);
using PlayerCountdownDone = void NFS_THISCALL(void*);
} // namespace

void* RaceParticipantReadiness::FindPlayer(void* racer) {
    const unsigned handle = Field<unsigned>(racer, 0);
    if (handle == 0) return nullptr;
    // Count precedes the base read; the original forms a wrapped byte address.
    const unsigned count = ::nfs::sim::ReadBoundInterfaceCount();
    const unsigned first = ::nfs::sim::ReadBoundInterfaceDataWord();
    void* const pair = stl::FindPairByKey_5d51f0(reinterpret_cast<void*>(first),
        reinterpret_cast<void*>(first + count * 8u), handle);
    if (pair == nullptr) return nullptr;
    void* const simable = Field<void*>(pair, 4);
    if (simable == nullptr) return nullptr;
    auto* const interfaces = static_cast<sim::InterfaceRegistry*>(Field<void*>(simable, 4));
    return interfaces->Find(CodeAddress(0x004040e0u));
}

void RaceParticipantReadiness::SetStagingIncoming(volatile unsigned* originalStaging) {
    const int initialCount = race::RaceStatus::ReadRacerCount(CurrentRace());
    // Native captures the whole formal after the initial count callback.
    const unsigned staging = *originalStaging;
    SetStagingHeld(staging, initialCount, originalStaging);
}

// A private packet keeps the captured word independent of the original formal,
// which is later reused to expose the engine-rev message channel.
__attribute__((noipa)) void RaceParticipantReadiness::SetStagingHeld(
    unsigned staging, int initialCount, volatile unsigned* originalStaging) {
    unsigned index = 0;
    int count = initialCount;
    while (Signed(index) < count) {
        void* const racer = race::RecordAt_5dbed0(CurrentRace(), index);
        void* const player = FindPlayer(racer);
        if (player != nullptr) Method<SetPlayerStaging>(player, 0x1c)(player, staging);
        ++index;
        count = race::RaceStatus::ReadRacerCount(CurrentRace());
    }
    if (static_cast<unsigned char>(staging) != 0) PublishEngineRev(originalStaging);
}

bool RaceParticipantReadiness::AllHumanPlayersDone() {
    unsigned index = 0;
    while (Signed(index) < race::RaceStatus::ReadRacerCount(CurrentRace())) {
        void* const racer = race::RecordAt_5dbed0(CurrentRace(), index);
        void* const player = FindPlayer(racer);
        if (player != nullptr && Method<PlayerHasFinished>(player, 0x58)(player) == 0 &&
            Field<unsigned char>(racer, 0x21) == 0 &&
            Field<unsigned char>(racer, 0x1c) == 0 &&
            Field<unsigned char>(racer, 0x1d) == 0 &&
            Field<unsigned char>(racer, 0x1e) == 0 &&
            Field<unsigned char>(racer, 0x1f) == 0) return false;
        ++index;
    }
    return true;
}

void RaceParticipantReadiness::NotifyCountdownDone() {
    unsigned index = 0;
    while (Signed(index) < race::RaceStatus::ReadRacerCount(CurrentRace())) {
        void* const racer = race::RecordAt_5dbed0(CurrentRace(), index);
        void* const player = FindPlayer(racer);
        if (player != nullptr) Method<PlayerCountdownDone>(player, 0x24)(player);
        ++index;
    }
    if (static_cast<unsigned char>(race::Pending_735620(
            reinterpret_cast<void*>(NFS_AT(onlineManagerStorage)))) != 0) ResetCountdownClock();
}

void RaceParticipantReadiness::ResetCountdownClock() {
    const int ticks = Global<int>(NFS_AT(publishedWorldClockTicks));
    const float scale = Global<float>(NFS_AT(sharedQuarterMillisecond));
    Global<float>(NFS_AT(onlineManagerStorage, offsetof(::nfs::copy::Bss_009B0FA0, field_34[1]))) =
        static_cast<float>(static_cast<long double>(ticks) * scale);
}

} // namespace nfs::lua
