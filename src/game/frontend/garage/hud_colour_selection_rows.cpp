#include "game/containers/intrusive_list_disposal.h"
#include "game/frontend/widgets/feobject.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/garage/hud_colour_selection_detail.h"

namespace nfs::frontend {
using namespace hud_colour_detail;

struct HudColourSelectionScreen::RowConstruction {
    HudColourRow* row;
    void* option;
    bool armed = true;
};

void HudColourSelectionScreen::ConstructRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (state.row != nullptr) {
        state.row->item.Initialize(0, nullptr, nullptr);
        At<unsigned>(state.row, 0) = NFS_AT(rdata_008B7518, 0x60);
        At<void*>(state.row, 0x4c) = state.option;
    }
    state.armed = false;
}

void HudColourSelectionScreen::ReleaseRow(void* payload) {
    auto& state = *static_cast<RowConstruction*>(payload);
    if (!state.armed)
        return;
    state.armed = false;
    ::nfs::memory::runtime::Release(state.row);
}

HudColourRow* HudColourSelectionScreen::CreateColourRow(void* option) {
    auto* const row = static_cast<HudColourRow*>(
        memory::runtime::Allocate(sizeof(HudColourRow)));
    RowConstruction state{row, option};
    platform::RunWithRuntimeCleanup(ConstructRow, ReleaseRow, &state);
    return Opaque(row);
}

void HudColourSelectionScreen::AppendColourRow(HudColourRow* row) {
    auto* const cell = Opaque(row != nullptr
        ? reinterpret_cast<HudColourLink*>(reinterpret_cast<unsigned char*>(row) + 4)
        : nullptr);
    HudColourLink* const tail = View(this)->colours.previous;
    At<HudColourLink*>(tail, 0) = cell;
    View(this)->colours.previous = cell;
    At<HudColourLink*>(cell, 4) = tail;
    At<HudColourLink*>(cell, 0) = &colours;
}

void HudColourSelectionScreen::PlaceSelectionMarker(volatile unsigned* downCell) {
    float firstAcross;
    float firstDown;
    float* const downOutput = downCell != nullptr
        ? reinterpret_cast<float*>(const_cast<unsigned*>(downCell)) : &firstDown;
    ElementOrigin_514fd0(At<void*>(View(this)->selectedColour, 0x10),
        &firstAcross, downOutput);
    float secondAcross;
    float secondDown;
    ElementOrigin_514fd0(At<void*>(View(this)->selectedColour, 0x10),
        &secondAcross, &secondDown);
    const float heldDown = downCell != nullptr
        ? __builtin_bit_cast(float, *downCell) : firstDown;
    volatile float down = heldDown + Global<const float>(NFS_AT(rdata_008B7A78));
    void* const marker = View(this)->selectionMarker;
    volatile float across = secondAcross + Global<const float>(NFS_AT(rdata_008B7A74));
    PlaceElementOrigin_524cc0(marker, across, down);
}

void HudColourSelectionScreen::StepColour(volatile unsigned& directionCell) {
    const int direction = __builtin_bit_cast(int, directionCell);
    HudColourRow* const before = View(this)->selectedColour;
    if (direction == -1 || direction == 1) {
        void* const node = Opaque(before != nullptr
            ? static_cast<void*>(reinterpret_cast<unsigned char*>(before) + 4)
            : nullptr);
        void* link = At<void*>(node, direction == -1 ? 4 : 0);
        if (link == &colours)
            link = direction == -1 ? View(this)->colours.previous : View(this)->colours.next;
        View(this)->selectedColour = static_cast<HudColourRow*>(Owner(link));
    }
    HudColourRow* const after = View(this)->selectedColour;
    if (after == before)
        return;
    void* const container = View(this)->parts.field_38;
    At<void*>(container, 0x60) = At<void*>(after, 0x4c);
    SelectWidget(At<void*>(before, 0x10), 0x7ab5521au);
    SelectWidget(At<void*>(View(this)->selectedColour, 0x10), 0x249db7b7u);
    PlaceSelectionMarker(&directionCell);
    RefreshSlot(this);
}

void HudColourSelectionScreen::RebuildColourRows() {
    HudColourRow* const held = View(this)->selectedColour;
    if (held != nullptr) {
        SelectWidget(At<void*>(held, 0x10), 0x7ab5521au);
        View(this)->selectedColour = nullptr;
    }
    void* const container = View(this)->parts.field_38;
    if (container == nullptr)
        return;
    void* const head = static_cast<unsigned char*>(container) + 0x58;
    if (At<void*>(head, 0) == head)
        return;
    reinterpret_cast<::nfs::containers::IntrusiveObjectList*>(&colours)->Clear();
    void* const headEntry = sweep13::FindOrInsert_7aec00(Menu(), 0x84);
    void* const resolved = ResolveCar(0x84);
    unsigned counter = 0;
    void* link = At<void*>(head, 0);
    while (Owner(link) != Owner(head)) {
        void* const option = Owner(link);
        ++counter;
        HudColourRow* const row = CreateColourRow(option);
        // Native holds the package across HashFormatted, after row construction.
        const char* const package = static_cast<const char*>(Package(this));
        const unsigned name = str::HashFormatted(
            reinterpret_cast<const char*>(NFS_AT(rdata_008B7D74)), counter);
        void* const widget = SelectNodeOfKind1_5251a0(
            package, reinterpret_cast<const void*>(name));
        row->item.AdoptImage(widget);
        AppendColourRow(row);

        const unsigned red = ColourComponent(At<void*>(option, 0xc), NFS_AT(rdata_008A15D0));
        const unsigned green = ColourComponent(At<void*>(option, 0xc), NFS_AT(rdata_008A15C8));
        const unsigned blue = ColourComponent(At<void*>(option, 0xc), NFS_AT(rdata_008A15C0));
        const unsigned colour = ((((0xffffff00u | red) << 8) | green) << 8) | blue;
        At<unsigned>(row, 0x50) = colour;
        ::nfs::frontend::FEObject::PublishPackedColor(
            reinterpret_cast<::nfs::frontend::FEObject*>(widget),
            colour);

        void* const claimed = At<void*>(container, 0x60);
        if (claimed != nullptr) {
            if (claimed == option)
                View(this)->selectedColour = row;
        } else {
            void* const current = CurrentHud();
            bool selected = false;
            if (headEntry != nullptr && At<void*>(current, 0xc) ==
                At<void*>(At<void*>(headEntry, 0xc), 0xc)) {
                selected = FindNode_7aeca0(Menu(), option) != nullptr;
            } else if (At<void*>(current, 0xc) == resolved) {
                selected = RowMatches_7a4df0(Menu(), option) != 0;
            }
            if (selected) {
                View(this)->selectedColour = row;
                At<void*>(container, 0x60) = option;
            }
        }
        link = At<void*>(option, 4);
    }
    if (View(this)->selectedColour == nullptr)
        View(this)->selectedColour = static_cast<HudColourRow*>(Owner(View(this)->colours.next));
    PlaceSelectionMarker();
}

} // namespace nfs::frontend
