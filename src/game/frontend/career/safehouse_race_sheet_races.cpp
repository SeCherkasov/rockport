#include "game/race/status/race_publication.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/legacy/uitrackmapstreamer.h"
#include "game/frontend/career/safehouse_race_sheet.h"

#include <bit>
#include "game/race/parameters/race_parameters.h"
#include "game/race/database/race_database.h"
#include "game/race/database/race_bin.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
void NFS_THISCALL Construct_5881c0(void*, void*, void*);
}
namespace nfs::frontend {
namespace {
template<class T> volatile T& At(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
race::RaceDatabase* Database() {
    return Global<race::RaceDatabase*>(::nfs::race::PublishedRaceDatabase::Address());
}
unsigned EventCount(void* bin) {
    using Count = unsigned NFS_THISCALL(void*);
    return CodeAt<Count>(0x005dcf70u)(bin);
}
SafehouseRaceRow* LastRow(ArrayScroller* list) {
    using Count = int NFS_THISCALL(void*, void*);
    const int count = CodeAt<Count>(0x0045d3a0u)(&list->data, nullptr);
    return static_cast<SafehouseRaceRow*>(list->DatumAt(std::bit_cast<int>(static_cast<unsigned>(count) - 1u)));
}
}
struct SafehouseRaceSheet::RowConstruction {
    race::RaceParameters* participant;
    SafehouseRaceRow* block;
    bool credited = true;
};
void SafehouseRaceSheet::ReleaseRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (state.credited) {
        state.credited = false;
        using Release = void(void*, const void*, unsigned);
        ::nfs::memory::runtime::Release(state.block);
    }
}
void SafehouseRaceSheet::ConstructRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (state.block != nullptr) {
        using Lookup = void* NFS_THISCALL(void*, int);
        const int firstKind = static_cast<int>(state.participant->RaceType());
        void* const first = CodeAt<Lookup>(0x0056e010u)(
            Global<void*>(NFS_AT(bss_0091CF90, 0)), firstKind);
        const int secondKind = static_cast<int>(state.participant->RaceType());
        void* const second = CodeAt<Lookup>(0x0056e090u)(
            Global<void*>(NFS_AT(bss_0091CF90, 0)), secondKind);
        Construct_5881c0(state.block, second, first);
        auto* const row = static_cast<volatile SafehouseRaceRow*>(state.block);
        row->table = NFS_AT(rdata_0089C334, 8);
        row->race = state.participant;
    }
    state.credited = false;
}
unsigned char SafehouseRaceSheet::AddRace(race::RaceParameters* volatile& participantCell) {
    race::RaceParameters* participant = participantCell;
    asm volatile("" : "+r"(participant) : : "memory");
    const int kind = static_cast<int>(participant->RaceType());
    if (kind >= 9 && kind <= 10) return 0;
    auto* const block = static_cast<SafehouseRaceRow*>(
        memory::runtime::Allocate(sizeof(SafehouseRaceRow)));
    participantCell = reinterpret_cast<race::RaceParameters*>(block);
    asm volatile("" : "+r"(participant) : : "memory");
    RowConstruction state{participant, block};
    platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
    // Allocation failure still appends null and reports acceptance.
    races.AppendDatum(state.block);
    return 1;
}

void SafehouseRaceSheet::Refill() {
    races.ClearData();
    auto* const fields = static_cast<volatile SafehouseRaceSheet*>(this);
    if (fields->currentBinOnly != 0) {
        const unsigned key = Global<unsigned>(NFS_AT(bss_0091CA3C));
        auto* const bin = Database()->FindBin(key);
        for (unsigned index = 0; index < EventCount(bin); ++index) {
            const unsigned event = static_cast<race::RaceBin*>(bin)->EventHash(0xa7ef40efu, index);
            auto* record = Database()->FindByEventHash(event);
            if (AddRace(record) == 0) continue;
            static_cast<volatile SafehouseRaceRow*>(LastRow(&races))->unavailable = 0;
            using Flag = unsigned char NFS_THISCALL(void*, unsigned, int);
            if (CodeAt<Flag>(0x005dca70u)(Database(), event, 2) != 0)
                static_cast<volatile SafehouseRaceRow*>(LastRow(&races))->completed = 1;
        }
    } else {
        void* const career = At<void*>(Global<void*>(NFS_AT(bss_0091CF90)), 0x10);
        unsigned binIndex = At<unsigned char>(career, 0xb0);
        for (; binIndex <= ::nfs::race::RaceDatabase::ReadBinCount(static_cast<const ::nfs::race::RaceDatabase*>(Database())); ++binIndex) {
            auto* const bin = Database()->FindBin(binIndex);
            if (bin == nullptr) continue;
            for (unsigned index = 0; index < EventCount(bin); ++index) {
                // This branch holds the database before EventHash's callback.
                race::RaceDatabase* database = Database();
                asm volatile("" : "+r"(database) : : "memory");
                const unsigned event = static_cast<race::RaceBin*>(bin)->EventHash(0xa7ef40efu, index);
                asm volatile("" : "+r"(database) : : "memory");
                auto* record = database->FindByEventHash(event);
                if (AddRace(record) != 0)
                    static_cast<volatile SafehouseRaceRow*>(LastRow(&races))->unavailable = 0;
            }
        }
    }
    auto* const selected = static_cast<SafehouseRaceRow*>(fields->races.selected);
    fields->races.languageHash = 0x9ba78ba2u;
    if (selected != nullptr) {
        void* const mapObject = fields->mapWidget;
        race::RaceParameters* const selectedRace = static_cast<volatile SafehouseRaceRow*>(selected)->race;
        ::nfs::frontend::UITrackMapStreamer::Attach(
            reinterpret_cast<::nfs::frontend::UITrackMapStreamer*>(&map),
            selectedRace,
            mapObject,
            nullptr,
            nullptr);
    }
    races.ScrollToIndex(0);
    using Refresh = void NFS_THISCALL(void*);
    void* const table = reinterpret_cast<void*>(fields->races.table);
    At<Refresh*>(table, 8)(&races);
}
}  // namespace nfs::frontend
