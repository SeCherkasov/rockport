#include "game/frontend/widgets/slider_row_list.h"
#include "core/opaque.h"
#include <bit>

namespace nfs::frontend {
void NFS_THISCALL Measure_573170(void*);

void SliderRowList::AdoptRow(OptionRow* row) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    OptionRowLink* link = row != nullptr ? &row->listLink : nullptr;
    link = Opaque(link);
    OptionRowLink* tail = fields->rows.previous;
    static_cast<volatile OptionRowLink*>(tail)->next = link;
    fields->rows.previous = link;
    static_cast<volatile OptionRowLink*>(link)->previous = tail;
    static_cast<volatile OptionRowLink*>(link)->next = &rows;
    fields->displayRowCount = fields->displayRowCount + 1u;
    Measure_573170(row);
    MeasureBounds();
    if (fields->selectedRow == nullptr)
        fields->selectedRow = static_cast<OptionRow*>(NodeOf(fields->rows.next));
}
void* SliderRowList::DatumForRow(const void* wanted) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    if (fields->rows.next == &rows || fields->data.next == &data || wanted == nullptr) return nullptr;
    void* firstEnd = reinterpret_cast<unsigned char*>(this) + 4;
    void* secondEnd = reinterpret_cast<unsigned char*>(this) + 0xc;
    void* other = fields->firstVisible;
    OptionRowLink* link = fields->rows.next;
    for (;;) {
        void* row = NodeOf(link);
        if (row == firstEnd) return nullptr;
        if (row == wanted) return other;
        if (other == secondEnd) return nullptr;
        auto* otherLink = reinterpret_cast<OptionRowLink*>(reinterpret_cast<unsigned>(other) + 4u);
        OptionRowLink* nextOther = static_cast<volatile OptionRowLink*>(otherLink)->next;
        auto* rowLink = reinterpret_cast<OptionRowLink*>(reinterpret_cast<unsigned>(row) + 4u);
        link = static_cast<volatile OptionRowLink*>(rowLink)->next;
        other = NodeOf(nextOther);
    }
}
}  // namespace nfs::frontend

namespace nfs::frontend {
OptionRow* SliderRowList::RowForDatum(const void* wanted) {
    auto* fields = static_cast<volatile SliderRowList*>(this);
    if (fields->rows.next == &rows || fields->data.next == &data || wanted == nullptr) return nullptr;
    void* firstEnd = reinterpret_cast<unsigned char*>(this) + 4;
    void* secondEnd = reinterpret_cast<unsigned char*>(this) + 0xc;
    void* datum = fields->firstVisible;
    OptionRowLink* link = fields->rows.next;
    for (;;) {
        void* row = NodeOf(link);
        if (row == firstEnd) return nullptr;
        if (datum == wanted) return static_cast<OptionRow*>(row);
        if (datum == secondEnd) return nullptr;
        auto* datumLink = reinterpret_cast<OptionRowLink*>(reinterpret_cast<unsigned>(datum) + 4u);
        OptionRowLink* nextDatum = static_cast<volatile OptionRowLink*>(datumLink)->next;
        auto* rowLink = reinterpret_cast<OptionRowLink*>(reinterpret_cast<unsigned>(row) + 4u);
        link = static_cast<volatile OptionRowLink*>(rowLink)->next;
        datum = NodeOf(nextDatum);
    }
}
void SliderRowList::ScriptSelected(unsigned key) {
    OptionRow* selected = static_cast<volatile SliderRowList*>(this)->selectedRow;
    if (selected != nullptr) selected->SelectScript(key);
}
void SliderRowList::PublishDatum(void* datum, bool active) {
    AppendDatum(datum);
    if (active) EnableDatum(datum);
    else DisableDatum(datum);
}
int SliderRowList::DatumIndex(void* datum) {
    return std::bit_cast<int>(IndexOfDatum(datum));
}
void SliderRowList::SelectIndex(int index) {
    AdvanceFromStart(static_cast<unsigned>(index));
}
void SliderRowList::Relayout() {
    RefreshLayout(1);
}
}  // namespace nfs::frontend
