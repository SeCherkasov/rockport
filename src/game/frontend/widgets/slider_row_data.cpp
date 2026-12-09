#include "game/frontend/widgets/slider_row_list.h"
#include "game/frontend/widgets/option_text_datum.h"
#include "core/opaque.h"

namespace nfs::sweep22 {
void* NFS_THISCALL FindByName_586680(void*, const char*);
}

namespace nfs::frontend {

void* SliderRowList::AppendDatum(void* datum) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    OptionRowLink* link = datum != nullptr ? LinkOf(datum) : nullptr;
    link = Opaque(link);
    OptionRowLink* tail = fields->data.previous;
    static_cast<volatile OptionRowLink*>(tail)->next = link;
    fields->data.previous = link;
    static_cast<volatile OptionRowLink*>(link)->previous = tail;
    static_cast<volatile OptionRowLink*>(link)->next = &data;

    const unsigned count = fields->datumCount;
    void* first = fields->firstVisible;
    fields->datumCount = count + 1u;
    if (first == nullptr) {
        fields->firstVisible = NodeOf(fields->data.next);
        fields->viewPosition = 1;
    }
    void* selected = fields->selectedDatum;
    if (selected == nullptr) {
        selected = NodeOf(fields->data.next);
        fields->selectedDatum = selected;
    }
    return selected;
}

void SliderRowList::DropData() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    while (fields->data.next != &data) {
        OptionRowLink* link = fields->data.next;
        OptionRowLink* next = static_cast<volatile OptionRowLink*>(link)->next;
        OptionRowLink* previous = static_cast<volatile OptionRowLink*>(link)->previous;
        static_cast<volatile OptionRowLink*>(previous)->next = next;
        static_cast<volatile OptionRowLink*>(next)->previous = previous;
        // The native deleting path subtracts four without the iterator's
        // null adjustment, after both physical unlink stores.
        void* datum = reinterpret_cast<void*>(reinterpret_cast<unsigned>(link) - 4u);
        if (datum != nullptr) {
            auto* table = *static_cast<OptionTextDatum::Table**>(datum);
            table->deleteDatum(datum, 1);
        }
    }
    fields->selectedDatum = nullptr;
    fields->firstVisible = nullptr;
    fields->datumCount = 0;
}

void* SliderRowList::FindDatum(const char* name) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    OptionRowLink* link = fields->data.next;
    if (link == &data) return nullptr;
    void* datum = NodeOf(link);
    void* const end = NodeOf(&data);
    while (datum != end) {
        if (sweep22::FindByName_586680(datum, name) != nullptr) return datum;
        datum = NodeOf(static_cast<volatile OptionRowLink*>(LinkOf(datum))->next);
    }
    return nullptr;
}

unsigned SliderRowList::IndexOfDatum(const void* wanted) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    void* datum = NodeOf(fields->data.next);
    void* const end = NodeOf(&data);
    unsigned index = 1;
    for (;;) {
        if (datum == end) return 0;
        if (datum == wanted) return index;
        datum = NodeOf(static_cast<volatile OptionRowLink*>(LinkOf(datum))->next);
        ++index;
    }
}

bool SliderRowList::ListsEmpty() const {
    auto* fields = static_cast<const volatile SliderRowList*>(this);
    return fields->rows.next == &rows || fields->data.next == &data;
}

void SliderRowList::SynchronizeRowFlags() {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    OptionRowLink* first = fields->rows.next;
    auto* datum = static_cast<OptionTextDatum*>(DatumForRow(NodeOf(first)));
    auto* row = static_cast<OptionRow*>(NodeOf(first));
    auto* const end = static_cast<OptionRow*>(NodeOf(&rows));
    while (row != end) {
        if (static_cast<volatile OptionTextDatum*>(datum)->enabled != 0) {
            if (datum != fields->selectedDatum)
                static_cast<volatile OptionRow*>(row)->enabled = 1;
        } else {
            static_cast<volatile OptionRow*>(row)->enabled = 0;
        }
        // Datum advances before the display row, including null continuations.
        datum = static_cast<OptionTextDatum*>(NodeOf(
            static_cast<volatile OptionRowLink*>(LinkOf(datum))->next));
        row = static_cast<OptionRow*>(NodeOf(
            static_cast<volatile OptionRowLink*>(LinkOf(row))->next));
    }
}

void SliderRowList::EnableDatum(void* datum) {
    if (datum == nullptr || ListsEmpty()) return;
    static_cast<volatile OptionTextDatum*>(datum)->enabled = 1;
    OptionRow* row = RowForDatum(datum);
    if (row != nullptr && row != static_cast<volatile SliderRowList*>(this)->selectedRow)
        static_cast<volatile OptionRow*>(row)->enabled = 1;
}

void SliderRowList::DisableDatum(void* datum) {
    if (datum == nullptr || ListsEmpty()) return;
    static_cast<volatile OptionTextDatum*>(datum)->enabled = 0;
    OptionRow* row = RowForDatum(datum);
    if (row == nullptr) return;
    auto* fields = static_cast<volatile SliderRowList*>(this);
    if (datum == fields->selectedDatum) {
        OptionRowLink* edge;
        if (Scroll(1) != 0) {
            edge = fields->rows.previous;
        } else {
            if (Scroll(-1) == 0) return;
            edge = fields->rows.next;
        }
        if (row == NodeOf(edge)) return;
    }
    static_cast<volatile OptionRow*>(row)->enabled = 0;
}

}  // namespace nfs::frontend
