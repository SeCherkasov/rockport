#include "game/frontend/widgets/slider_row_list.h"
#include "game/frontend/packages/fepackage.h"

namespace nfs::frontend {
namespace {
using NotifySelection = void NFS_THISCALL(void*);
constexpr unsigned kReleased = 0x7ab5521au;
constexpr unsigned kSelected = 0x249db7b7u;
}

void SliderRowList::ResolveWindowSelection() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    void* selected = fields->selectedDatum;
    const unsigned index = IndexOfDatum(selected);
    const unsigned position = fields->viewPosition;
    if (index >= position && index < fields->displayRowCount + position) {
        OptionRow* row = fields->selectedRow;
        fields->selectionDirty = 0;
        if (row == nullptr) {
            fields->selectedRow = RowForDatum(selected);
            CodeAt<NotifySelection>(0x005110d0u)(this);
        }
    } else {
        const char* screen = fields->packageName;
        fields->selectionDirty = 1;
        ::nfs::frontend::FEPackage::SelectCurrentObjectScript(screen, 0x06745352u, 0x0016a259u, 1);
    }
}

unsigned char SliderRowList::MoveWindow(int steps) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    if (fields->rows.next == &rows || fields->data.next == &data) return 0;
    const unsigned count = fields->datumCount;
    const unsigned rowsShown = fields->displayRowCount;
    if (count <= rowsShown) return 0;
    void* const oldFirst = fields->firstVisible;
    OptionRow* marker = fields->selectedRow;

    if (steps >= 1) {
        const unsigned span = count - rowsShown;
        do {
            unsigned position = fields->viewPosition;
            if (position > span) break;
            if (marker != nullptr) {
                if (marker == NodeOf(fields->rows.next)) marker = nullptr;
                else marker = static_cast<OptionRow*>(PreviousNode(marker));
            }
            void* first = NextNode(fields->firstVisible);
            ++position;
            --steps;
            fields->firstVisible = first;
            fields->viewPosition = position;
        } while (steps >= 1);
    }
    if (steps <= -1) {
        do {
            void* boundary = NodeOf(fields->data.next);
            if (fields->firstVisible == boundary) break;
            if (marker != nullptr) {
                fields->selectedRow->SelectScript(kReleased);
                if (marker == NodeOf(fields->rows.previous)) marker = nullptr;
                else marker = static_cast<OptionRow*>(NextNode(marker));
            }
            void* first = PreviousNode(fields->firstVisible);
            unsigned position = fields->viewPosition - 1u;
            ++steps;
            fields->firstVisible = first;
            fields->viewPosition = position;
        } while (steps <= -1);
    }

    OptionRow* oldMarker = fields->selectedRow;
    if (marker != oldMarker) {
        oldMarker->SelectScript(kReleased);
        fields->selectedRow = marker;
        if (marker != nullptr) marker->SelectScript(kSelected);
    }
    if (oldFirst == fields->firstVisible) return 0;
    ResolveWindowSelection();
    SynchronizeRowFlags();
    RefreshAfterScroll();
    return 1;
}
}  // namespace nfs::frontend
