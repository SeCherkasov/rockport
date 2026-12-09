#include "game/sim/interface_index_storage.h"
#include "game/race/status/race_publication.h"
#include "game/message/events/event_record_storage.h"
#include "game/sim/world.h"
#include "game/lua/bindings/post_race_script_flow.h"
#include "game/lua/bindings/post_race_presentation.h"
#include "game/race/status/race_status.h"
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/sim/interface_registry.h"
#include "game/message/events/arena.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep06 { unsigned NFS_THISCALL TailDelegate_404a70(void*); }
namespace nfs::race {
void* NFS_THISCALL RecordAt_5dbed0(void*, unsigned);
void* NFS_THISCALL FindRecordByPairValue_5e8b20(void*, const void*);
}
namespace nfs::stl {
void NFS_THISCALL GRaceStatus_ClearCheckpoints(void*);
void* FindPairByKey_5d51f0(const void*, const void*, unsigned);
}
namespace nfs::message {
void* NFS_THISCALL InitId_5117c0(void*);
void* NFS_THISCALL Post_654af0(void*, unsigned);
}
namespace nfs::memory { void* BumpAllocate(unsigned); }

namespace nfs::lua {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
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
using IsPlayer = unsigned char NFS_THISCALL(void*);
using Stop = void NFS_THISCALL(void*);

struct SummaryConstruction {
    void* player;
    void* allocation;
    bool armed;
};
void ConstructSummary(void* payload) {
    auto& state = *static_cast<SummaryConstruction*>(payload);
    ::nfs::message::EventRecordStorage::InitializeOne(
        state.allocation,
        NFS_AT_INT(rdata_008A7500, __builtin_offsetof(::nfs::copy::Rdata_008A7500, field_14)),
        state.player);
    state.armed = false;
}
void ReleaseSummary(void* payload) {
    auto& state = *static_cast<SummaryConstruction*>(payload);
    if (state.armed) {
        state.armed = false;
        message::EventArena::Account(state.allocation);
    }
}
} // namespace

int PostRaceScriptFlow::RankingIncoming(const volatile unsigned* arguments) {
    if (::nfs::sim::SimulationWorld::UserMode() == 1) return Signed(arguments[1]);
    auto* const status = CurrentRace();
    if (status == nullptr || static_cast<volatile race::RaceStatus*>(status)->mode == 1)
        return Signed(arguments[1]);
    // The first formal is held only after the mode callback and mode guards.
    void* const racer = reinterpret_cast<void*>(arguments[0]);
    if (racer != nullptr && Method<IsPlayer>(racer, 0x24)(racer) != 0 &&
        sweep06::TailDelegate_404a70(CurrentRace()) == 5) {
        race::RaceStatus::FinalizeRaceStats(CurrentRace());
        CurrentRace()->SortStandings();
        void* const info = race::FindRecordByPairValue_5e8b20(CurrentRace(), racer);
        if (info != nullptr) return Field<int>(info, 0x10);
    }
    // Every fallback path reads the current original second formal.
    return Signed(arguments[1]);
}

void PostRaceScriptFlow::Abandon() {
    CurrentRace()->StopMasterTimer();
    CurrentRace()->SetNextCheckpointPosition(nullptr);
    stl::GRaceStatus_ClearCheckpoints(CurrentRace());
    if (static_cast<volatile race::RaceStatus*>(CurrentRace())->mode == 2) {
        attrib::GameplayManager::Current()->UnspawnAllCharacters();
        attrib::GameplayManager::Current()->ClearStockCars();
    }
    DetachRacers();
}

void PostRaceScriptFlow::DetachRacers() {
    unsigned index = 0;
    while (Signed(index) < race::RaceStatus::ReadRacerCount(CurrentRace())) {
        DetachRacer(index);
        ++index;
    }
}

void PostRaceScriptFlow::DetachRacer(unsigned index) {
    void* const info = race::RecordAt_5dbed0(CurrentRace(), index);
    const unsigned handle = Field<unsigned>(info, 0);
    if (handle == 0) return;
    // Native reads count before base; compute the end with wrapped 32-bit math.
    const unsigned count = Global<unsigned>(NFS_AT(bss_0092FEB0, offsetof(::nfs::copy::Bss_0092FEB0, count_0C)));
    const unsigned first = Global<unsigned>(NFS_AT(bss_0092FEB0, offsetof(::nfs::copy::Bss_0092FEB0, field_04)));
    void* const pair = stl::FindPairByKey_5d51f0(reinterpret_cast<void*>(first),
        reinterpret_cast<void*>(first + count * 8u), handle);
    if (pair == nullptr) return;
    void* const simable = Field<void*>(pair, 4);
    if (simable == nullptr) return;
    auto* const interfaces = static_cast<sim::InterfaceRegistry*>(Field<void*>(simable, 4));
    void* const face = interfaces->Find(CodeAddress(0x00403850u));
    if (face != nullptr) Method<Stop>(face, 0x0c)(face);
}

void PostRaceScriptFlow::Enter() {
    race::RaceStatus::FinalizeRaceStats(CurrentRace());
    Abandon();
    auto* const status = CurrentRace();
    if (static_cast<volatile race::RaceStatus*>(status)->mode == 2) {
        auto* const parameters = static_cast<race::RaceParameters*>(
            static_cast<volatile race::RaceStatus*>(status)->parameters);
        // Native still calls FindWinner if the held parameters pointer is null.
        race::RaceStatus::FindWinningPlayerInfo(status);
        if (parameters != nullptr && parameters->Read<unsigned char>(0x40f9929fu) != 0) {
            PublishOutro(parameters);
            return;
        }
    }
    PostRacePresentation::Show(true);
}

void PostRaceScriptFlow::PublishOutro(const race::RaceParameters* parameters) {
    unsigned message[4];
    void* const built = message::InitId_5117c0(message);
    message::Post_654af0(built, 0x20d60dbfu);
    // Capture the database before EventHash, which may call out.
    auto* const database = Global<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
    const unsigned hash = parameters->EventHash();
    race::RaceScore* const score = database->FindOrClaimScore(hash);
    static_cast<volatile race::RaceScore*>(score)->flags |= 2u;
}

void PostRaceScriptFlow::ShowSummary() {
    if (::nfs::sim::SimulationWorld::UserMode() == 1) return;
    constexpr unsigned countOffset = ::nfs::sim::kWorldPlayerCountOffset;
    constexpr unsigned arrayOffset = ::nfs::sim::kWorldPlayerWordsOffset;
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(countOffset)) == 0) return;
    void* const players = Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(arrayOffset));
    void* const player = Field<void*>(players, 0);
    if (player == nullptr) return;
    void* const allocation = memory::BumpAllocate(12);
    if (allocation == nullptr) return;
    SummaryConstruction state{player, allocation, true};
    platform::RunWithRuntimeCleanup(ConstructSummary, ReleaseSummary, &state);
}

} // namespace nfs::lua
