#include "game/car/parts/car_part_texture_names.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/selectable_part_record.h"
#include "game/frontend/garage/customization_part_offers.h"
#include "game/frontend/garage/part_style_selection_detail.h"
#include "game/frontend/garage/carcustomizemanager.h"

namespace nfs::frontend {
using namespace part_style_detail;

struct PartStyleSelectionScreen::CandidateRows {
    PartStyleSelectionScreen* screen;
    void* const volatile* wanted;
    CandidateLink head;
    bool armed = false;
};

void PartStyleSelectionScreen::ReleaseCandidates(void* payload) {
    auto& state = *static_cast<CandidateRows*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    reinterpret_cast<::nfs::frontend::SelectablePartList*>(&state.head)->Clear();
}

void PartStyleSelectionScreen::AppendCandidate(void* candidate) {
    const int kind = At<int>(candidate, 0x14);
    const unsigned category = View(this)->parts.category;
    void* const swatch = CodeAt<void* NFS_THISCALL(void*, unsigned, int)>(
        0x007b5ef0u)(Menu(), category, kind);
    const unsigned char alternate = ::nfs::frontend::customization_mode::IsBackRoom();
    void* const heldPart = At<void*>(candidate, 0xc);
    unsigned title = alternate != 0 ? 0xc51a4f62u : 0xbb034ea6u;
    const unsigned carbonKey = str::Hash(reinterpret_cast<const char*>(NFS_AT(carbonFibreMaterialName)));
    const unsigned carbon = CodeAt<unsigned NFS_THISCALL(void*, unsigned, unsigned)>(
        0x00747ac0u)(heldPart, carbonKey, 0);
    if (carbon != 0) {
        title = ::nfs::frontend::customization_mode::IsBackRoom() != 0 ? 0x611d142au : 0x4d1c18bau;
    }
    const unsigned level = At<unsigned char>(At<void*>(candidate, 0xc), 5) >> 5;
    const unsigned extra = CustomizationPartOffers::SelectionStatus(
        reinterpret_cast<const SelectablePartRecord*>(candidate), 0);
    // Keep the accepted six-word row provider's complete native argument cells.
    AddItem_7b1740(this, reinterpret_cast<unsigned>(candidate), title,
        reinterpret_cast<void*>(level), nullptr, reinterpret_cast<unsigned>(swatch), extra);
}

void PartStyleSelectionScreen::FillBody(void* payload) {
    auto& state = *static_cast<CandidateRows*>(payload);
    auto* const screen = state.screen;
    void* const list = reinterpret_cast<unsigned char*>(screen) + 0x2c;
    Slot<void NFS_THISCALL(void*)>(list, 0xc)(list);
    Slot<void NFS_THISCALL(void*)>(list, 0x3c)(list);
    state.head.next = &state.head;
    state.head.previous = &state.head;
    state.armed = true;
    unsigned kind = 0x2cu;
    auto* const partList = reinterpret_cast<SelectablePartList*>(&state.head);
    const unsigned wanted = 0u;
    static_cast<CarCustomizeManager*>(Menu())->CollectSelectableParts(kind, partList, wanted);
    unsigned rowNumber = 1;
    while (At<CandidateLink*>(&state.head, 0) != &state.head) {
        CandidateLink* const link = At<CandidateLink*>(&state.head, 0);
        CandidateLink* const next = At<CandidateLink*>(link, 0);
        CandidateLink* const previous = At<CandidateLink*>(link, 4);
        At<CandidateLink*>(previous, 0) = next;
        At<CandidateLink*>(next, 4) = previous;
        void* const part = At<void*>(link, 8);
        const int style = View(screen)->style;
        void* const candidate = reinterpret_cast<unsigned char*>(link) - 4;
        if (static_cast<int>(At<unsigned char>(part, 5) & 0x1fu) != style &&
            (At<unsigned char>(part, 5) & 0x1fu) != 4u) {
            Slot<void NFS_THISCALL(void*, unsigned)>(candidate, 0)(candidate, 1);
            continue;
        }
        screen->AppendCandidate(candidate);
        volatile int& position = Position(screen);
        if (position == 1) {
            void* const wanted = *state.wanted;
            if (wanted != nullptr && At<void*>(candidate, 0xc) == wanted)
                position = __builtin_bit_cast(int, rowNumber);
            ++rowNumber;
        }
    }
    screen->SelectRememberedPosition(list);
    state.armed = false;
    reinterpret_cast<::nfs::frontend::SelectablePartList*>(&state.head)->Clear();
}

void PartStyleSelectionScreen::FillRows(void* const volatile& wanted) {
    CandidateRows state{this, &wanted, {nullptr, nullptr}};
    platform::RunWithRuntimeCleanup(FillBody, ReleaseCandidates, &state);
}

} // namespace nfs::frontend
