#include "game/frontend/widgets/slider_row_list.h"
#include "game/frontend/widgets/option_text_datum.h"

namespace nfs::frontend {
namespace {
constexpr unsigned kReleased = 0x7ab5521au;
constexpr unsigned kSelected = 0x249db7b7u;
using NotifySelection = void NFS_THISCALL(void*);
}

unsigned char SliderRowList::StepSelectedRow(int direction) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    OptionRow* row = fields->selectedRow;
    if (direction == 1 || direction == -1) {
        // The bound is the captured link VALUE, not the embedded sentinel.
        OptionRowLink* bound = direction == 1 ? fields->rows.previous : fields->rows.next;
        OptionRow* const end = static_cast<OptionRow*>(NodeOf(bound));
        if (row == end) return 0;
        void* datum = DatumForRow(row);
        do {
            if (direction == 1) {
                row = static_cast<OptionRow*>(NextNode(row));
                datum = NextNode(datum);
            } else {
                row = static_cast<OptionRow*>(PreviousNode(row));
                datum = PreviousNode(datum);
            }
            if (row == nullptr || row == end) break;
        } while (static_cast<volatile OptionTextDatum*>(datum)->enabled == 0);
    }
    OptionRow* old = fields->selectedRow;
    if (row == old) return 0;
    old->SelectScript(kReleased);
    fields->selectedRow = row;
    row->SelectScript(kSelected);
    return 1;
}

void SliderRowList::RetreatMarkedRow() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    OptionRow* old = fields->selectedRow;
    if (old != nullptr) old->SelectScript(kReleased);
    // SelectScript may have replaced the selected row.
    OptionRow* previous = static_cast<OptionRow*>(PreviousNode(fields->selectedRow));
    fields->selectedRow = previous;
    if (previous != nullptr) previous->SelectScript(kSelected);
}

void SliderRowList::PrepareDatumRemoval(void* datum) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    const unsigned leavingIndex = IndexOfDatum(datum);
    const unsigned firstIndex = IndexOfDatum(fields->firstVisible);
    void* selected = fields->selectedDatum;
    const unsigned selectedIndex = IndexOfDatum(selected);

    if (datum == selected) {
        if (selected != NodeOf(fields->data.previous)) {
            fields->selectedDatum = NextNode(selected);
            void* first = fields->firstVisible;
            if (datum == first) fields->firstVisible = NextNode(first);
            return;
        }
        OptionRowLink* firstLink = fields->data.next;
        if (selected == NodeOf(firstLink)) {
            fields->selectedDatum = nullptr;
            fields->firstVisible = nullptr;
            return;
        }
        fields->selectedDatum = PreviousNode(selected);
        void* first = fields->firstVisible;
        if (first != NodeOf(firstLink)) {
            fields->firstVisible = PreviousNode(first);
            return;
        }
        OptionRowLink* firstRowLink = fields->rows.next;
        OptionRow* row = fields->selectedRow;
        if (row == NodeOf(firstRowLink)) return;
        fields->selectedRow = static_cast<OptionRow*>(PreviousNode(row));
        CodeAt<NotifySelection>(0x005110d0u)(this);
        return;
    }

    void* first = fields->firstVisible;
    if (datum == first) {
        if (first != NodeOf(fields->data.next)) {
            fields->firstVisible = PreviousNode(first);
            return;
        }
        if (first == NodeOf(fields->data.previous)) {
            fields->selectedDatum = nullptr;
            fields->firstVisible = nullptr;
            return;
        }
        fields->firstVisible = NextNode(first);
        RetreatMarkedRow();
        return;
    }

    if (leavingIndex > firstIndex && leavingIndex < selectedIndex) {
        OptionRowLink* firstLink = fields->data.next;
        if (first != NodeOf(firstLink)) fields->firstVisible = PreviousNode(first);
        const unsigned rowsShown = fields->displayRowCount;
        const unsigned count = fields->datumCount;
        if (rowsShown <= count &&
            fields->firstVisible != NodeOf(firstLink)) return;
        RetreatMarkedRow();
        return;
    }
    if (leavingIndex <= selectedIndex) return;
    const unsigned rowsShown = fields->displayRowCount;
    const unsigned count = fields->datumCount;
    if (rowsShown + firstIndex <= count) return;
    if (first == NodeOf(fields->data.next)) return;
    fields->firstVisible = PreviousNode(first);
    CodeAt<NotifySelection>(0x005110b0u)(this);
    fields->selectedRow = static_cast<OptionRow*>(NextNode(fields->selectedRow));
    CodeAt<NotifySelection>(0x005110d0u)(this);
}
}  // namespace nfs::frontend
