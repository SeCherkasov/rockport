#include "game/attrib/vaults/gameplay_manager.h"
#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/career/rap_sheet_race_events_detail.h"
#include "game/memory/runtime_memory.h"
#include "platform/runtime_cleanup.h"
#include <bit>

namespace nfs::frontend {
using namespace race_events_detail;
RaceEventRow* RapSheetRaceEventsScreen::RowAt(unsigned index) { return ReadRow(&events, index); }
unsigned RapSheetRaceEventsScreen::SelectionPosition() {
    void* const selected = static_cast<volatile RapSheetRaceEventsScreen*>(this)->events.selected;
    return Count(&events.data, selected == nullptr ? nullptr : Field(selected, 4)) - 1u;
}
void RapSheetRaceEventsScreen::HideEventIcons() {
    auto& fields = *static_cast<volatile RapSheetRaceEventsScreen*>(this);
    for (unsigned number = 1; number <= 9; ++number) {
        const unsigned key = str::HashFormatted(Text(NFS_AT(rdata_0089D8A4)), number);
        const char* const package = fields.base.packageName;
        void* const widget = FindIcon(package, key);
        if (widget == nullptr) continue;
        const unsigned flags = At<unsigned>(widget, 0x1c);
        const unsigned kind = At<unsigned>(widget, 0x18);
        At<unsigned>(widget, 0x1c) = flags | 0x2400001u;
        if (kind == 5) {
            void* child = At<void*>(widget, 0x64);
            int count = At<int>(widget, 0x60);
            while (count > 0) {
                MarkSubtree(child);
                child = At<void*>(child, 4);
                --count;
            }
        }
    }
}
struct RapSheetRaceEventsScreen::RowConstruction {
    RapSheetRaceEventsScreen* screen;
    RaceEventRow* block;
    unsigned index;
    bool credited = true;
};
void RapSheetRaceEventsScreen::ConstructRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (state.block != nullptr) {
        const int mappedIndex = At<signed char>(state.screen, 0xec + state.index);
        const unsigned ordinal = state.index + 1u;
        const unsigned name =
            shape19::HashFormattedWith<NFS_COPY_LOCATION(rdata_008A10A8)>(ordinal);
        const unsigned picture = Pick_56de70(Global<void*>(NFS_AT(bss_0091CF90)), ordinal);
        Construct_5881c0(state.block, Pointer(picture), Pointer(name));
        At<int>(state.block, 0x18) = mappedIndex;
        At<unsigned>(state.block, 0) = NFS_AT(rdata_0089C3CC, 0x10);
    }
    state.credited = false;
}
void RapSheetRaceEventsScreen::ReleaseRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (!state.credited) return;
    state.credited = false;
    // The row's placement descriptor is read from the native 0x8709F0 funclet.
    ::nfs::memory::runtime::Release(state.block);
}
void RapSheetRaceEventsScreen::BuildRows() {
    events.ClearData();
    const unsigned tier = At<unsigned char>(Profile(), 0xb0);
    HideEventIcons();
    for (unsigned index = 0;
         index < attrib::GameplayManager::BountySpawnPointCount(
             static_cast<const attrib::GameplayManager*>(World()));
         ++index) {
        const unsigned slot = attrib::ReadListedWord_5e47c0(World(), index);
        // The native byte map is indexed from +0xEB; slot zero can alias the
        // high byte of mapWidget and is deliberately not normalized here.
        At<unsigned char>(this, 0xeb + slot) = static_cast<unsigned char>(index);
    }
    for (unsigned index = 0;
         index < attrib::GameplayManager::BountySpawnPointCount(
             static_cast<const attrib::GameplayManager*>(World()));
         ++index) {
        if (index >= 4 && (index >= 8 || tier > 0xc) && tier > 8) continue;
        auto* const block = static_cast<RaceEventRow*>(memory::runtime::Allocate(0x1c));
        RowConstruction state{this, block, index};
        platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
        events.AppendDatum(block);
    }
    static_cast<volatile RapSheetRaceEventsScreen*>(this)->events.languageHash = 0xb5117fdeu;
    events.ScrollToIndex(0);
    PreviewSelection();
    Slot<FinishFn>(&events, 8)(&events);
}
unsigned RapSheetRaceEventsScreen::Query(unsigned key, unsigned value) {
    auto& fields = *static_cast<volatile RapSheetRaceEventsScreen*>(this);
    if (key == 0x7b6b89d7u && fields.inRace != 0) return 0xffffffffu;
    if (At<unsigned char>(fields.events.selected, 0x16) != 0) return 7;
    return value;
}
}  // namespace nfs::frontend
