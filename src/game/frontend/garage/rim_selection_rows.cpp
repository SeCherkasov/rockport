#include "game/frontend/garage/selectable_part_record.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "game/frontend/garage/rim_selection_detail.h"
#include "game/frontend/garage/carcustomizemanager.h"

namespace nfs::frontend {
using namespace rim_selection_detail;

struct RimSelectionScreen::CandidateRows {
    RimSelectionScreen* screen;
    volatile int* position;
    RimOptionLink ring;
    bool armed = false;
};

void RimSelectionScreen::ReleaseCandidates(void* payload) {
    auto& state = *static_cast<CandidateRows*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    reinterpret_cast<::nfs::frontend::SelectablePartList*>(&state.ring)->Clear();
}

void RimSelectionScreen::AppendMatchingRows(CandidateRows& state) {
    int found = 0;
    int row = 1;
    void* chosen = nullptr;
    if (*state.position == -1)
        chosen = InstalledRim();

    while (At<RimOptionLink*>(&state.ring, 0) != &state.ring) {
        RimOptionLink* const link = At<RimOptionLink*>(&state.ring, 0);
        RimOptionLink* const next = At<RimOptionLink*>(link, 0);
        RimOptionLink* const previous = At<RimOptionLink*>(link, 4);
        At<RimOptionLink*>(previous, 0) = next;
        At<RimOptionLink*>(next, 4) = previous;
        auto* const option = reinterpret_cast<RimOption*>(
            reinterpret_cast<unsigned char*>(link) - 4);
        const int size = DiameterAttribute(At<void*>(option, 0xc));
        if (size != View(this)->diameter) {
            Slot<void NFS_THISCALL(void*, unsigned)>(option, 0)(option, 1);
            continue;
        }

        const int level = At<int>(option, 0x14);
        const unsigned category = View(this)->parts.category;
        void* const swatch = CodeAt<void* NFS_THISCALL(void*, unsigned, int)>(
            0x007b5ef0u)(Menu(), category, level);
        void* const record = At<void*>(option, 0xc);
        const unsigned kind = At<unsigned char>(record, 5) >> 5;
        const unsigned extra = CustomizationPartOffers::SelectionStatus(
            reinterpret_cast<const SelectablePartRecord*>(option), 0);
        AddItem_7b1740(this, reinterpret_cast<unsigned>(option), 0x0294d2a3u,
            reinterpret_cast<void*>(kind), nullptr, reinterpret_cast<unsigned>(swatch), extra);
        if (chosen != nullptr && At<void*>(option, 0xc) == chosen)
            found = row;
        row = WrappedAdd(row, 1u);
    }

    // This is the native incoming S+4 cell, not a private replacement.
    if (*state.position == -1)
        *state.position = chosen != nullptr ? found : 1;
}

void RimSelectionScreen::SelectRebuiltRow(volatile int& position) {
    void* const scroller = Scroller(this);
    const int pending = Global<int>(NFS_AT(bss_009B9E84));
    if (View(this)->parts.field_129 != 0) {
        At<unsigned char>(scroller, 0xf0) = 0;
        At<unsigned char>(scroller, 0xed) = 1;
        At<unsigned char>(scroller, 0xee) = 0;
        At<unsigned>(scroller, 0xe4) = 0;
    }
    if (pending != 0) {
        Slot<void NFS_THISCALL(void*, int)>(scroller, 0x40)(scroller, pending);
        Global<int>(NFS_AT(bss_009B9E84)) = 0;
    } else {
        const int selected = position;
        Slot<void NFS_THISCALL(void*, int)>(scroller, 0x40)(scroller, selected);
    }
}

void RimSelectionScreen::PopulateRows(void* payload) {
    auto& state = *static_cast<CandidateRows*>(payload);
    auto* const screen = state.screen;
    void* const scroller = Scroller(screen);
    Slot<void NFS_THISCALL(void*)>(scroller, 0xc)(scroller);
    Slot<void NFS_THISCALL(void*)>(scroller, 0x3c)(scroller);
    state.ring.next = &state.ring;
    state.ring.previous = &state.ring;
    state.armed = true;
    const unsigned filter = screen->CategoryFilter();
    unsigned kind = 0x42u;
    auto* const partList = reinterpret_cast<SelectablePartList*>(&state.ring);
    static_cast<CarCustomizeManager*>(Menu())->CollectSelectableParts(kind, partList, filter);
    screen->AppendMatchingRows(state);
    screen->SelectRebuiltRow(*state.position);
    state.armed = false;
    reinterpret_cast<::nfs::frontend::SelectablePartList*>(&state.ring)->Clear();
}

void RimSelectionScreen::RebuildRowsArgument(volatile int& position) {
    CandidateRows state{this, &position, {nullptr, nullptr}};
    platform::RunWithRuntimeCleanup(PopulateRows, ReleaseCandidates, &state);
}

void RimSelectionScreen::RebuildRows(int position) {
    RebuildRowsArgument(position);
}

} // namespace nfs::frontend
