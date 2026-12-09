#include "game/frontend/widgets/array_scroller.h"

#include "core/opaque.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::stl {
void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned);
}  // namespace nfs::stl

namespace nfs::frontend {
namespace {
template <class T>
volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(
        reinterpret_cast<unsigned>(object) + offset);
}

const void* Hook(void* datum) {
    return datum == nullptr ? nullptr :
        reinterpret_cast<const void*>(reinterpret_cast<unsigned>(datum) + 4u);
}

void* Record(void* hook) {
    return hook == nullptr ? nullptr :
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(hook) - 4u);
}
}  // namespace

void ArrayScroller::SelectDatum(void* datum, unsigned first) {
    SelectDatumBorrowed(datum, &first);
}

void ArrayScroller::SelectDatumBorrowed(void* datum, const volatile unsigned* first) {
    if (Field<unsigned char>(datum, 0x14) == 0) {
        return;
    }
    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    const unsigned firstWord = *first;
    fields->firstVisible = std::bit_cast<int>(firstWord);
    const unsigned char layout = fields->selectionLayout;
    fields->selected = datum;
    if (layout == 0) {
        return;
    }
    int row = Count(&data, Hook(datum));
    row = Subtract(Subtract(row, fields->firstVisible), 1);
    if (row >= Count(&rows)) {
        return;
    }
    void* const link = stl::RingNodeAt_45d380(&rows, static_cast<unsigned>(row));
    if (link == nullptr) {
        return;
    }
    void* const record =
        reinterpret_cast<void*>(reinterpret_cast<unsigned>(link) - 4u);
    if (record == nullptr) {
        return;
    }
    void* const inner = Field<void*>(record, 0xc);
    const unsigned key = Field<unsigned>(inner, 0x10);
    void* const package = fields->packageName;
    using Report = void(void*, unsigned);
    CodeAt<Report>(0x00515e90u)(package, key);
}

void ArrayScroller::AppendDatum(void* datum) {
    void* link = nullptr;
    if (datum != nullptr) {
        link = reinterpret_cast<void*>(reinterpret_cast<unsigned>(datum) + 4u);
    }
    link = Opaque(link);
    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    void* const tail = fields->data.previous;
    Field<void*>(tail, 0) = link;
    fields->data.previous = link;
    Field<void*>(link, 4) = tail;
    Field<void*>(link, 0) = &data;
    if (fields->selected == nullptr) {
        SelectDatum(datum, 0);
    }
}

unsigned ArrayScroller::ScrollVerticalRegisters(int direction) {
    return ScrollVerticalBorrowed(&direction);
}

unsigned ArrayScroller::ScrollVerticalBorrowed(volatile int* directionCell) {
    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    if (Count(&data) == 0) {
        return 0;
    }
    void* datum = fields->selected;
    int target = Subtract(Count(&data, Hook(datum)), 1);
    int offset = fields->firstVisible;
    const int direction = *directionCell;
    if (direction == -1) {
        const int stride = fields->columnStride;
        target = Subtract(target, stride);
        if (fields->selectionLayout == 0) {
            const int count = fields->visibleCount;
            const int column = Multiply(Subtract(count, 1), stride);
            if (target >= column && target < Multiply(count, stride)) {
                target = Subtract(target, column);
            }
            offset = Subtract(offset, stride);
        } else if (target < offset) {
            offset = Subtract(offset, stride);
        }
        if (target >= 0) {
            const int back = Subtract(-1, target);
            int walked = 0;
            while (walked < Add(Count(&data, Hook(fields->selected)), back)) {
                datum = Record(Field<void*>(Opaque(datum), 8));
                walked = Add(walked, 1);
            }
        }
    } else if (direction == 1) {
        const int stride = fields->columnStride;
        target = Add(target, stride);
        if (fields->selectionLayout == 0) {
            if (target >= stride && target < Add(stride, stride)) {
                target = Add(
                    target, Multiply(Subtract(fields->visibleCount, 1), stride));
            }
            offset = Add(offset, stride);
        } else {
            if (target >= Count(&data)) {
                const int count = fields->visibleCount;
                const int height = fields->columnStride;
                const int whole = Multiply(
                    Add(Divide(Subtract(Count(&data), 1), height), 1), count);
                const int here = Multiply(
                    Add(Divide(SelectedIndex(), height), 1), count);
                if (whole > here) {
                    target = Subtract(Count(&data), 1);
                }
            }
            if (Add(Count(&rows), offset) <= target) {
                offset = Add(offset, fields->columnStride);
            }
        }
        if (target < Count(&data)) {
            // Native reuses incoming S4 as this loop's observable counter.
            *directionCell = 0;
            for (;;) {
                const int reached = Add(
                    Subtract(target, Count(&data, Hook(fields->selected))), 1);
                const int walked = *directionCell;
                if (walked >= reached) break;
                datum = Record(Field<void*>(Opaque(datum), 4));
                *directionCell = Add(*directionCell, 1);
            }
        }
    }
    if (datum != fields->selected) {
        const int stride = fields->columnStride;
        const int count = fields->visibleCount;
        int first = offset;
        if (target < offset) {
            first = Multiply(Divide(target, stride), stride);
        } else if (target > Add(Multiply(count, stride), offset)) {
            first = Multiply(Add(Subtract(Divide(target, stride), count), 1), stride);
        }
        SelectDatum(datum, static_cast<unsigned>(first));
        UpdateScrollBar();
        fields->selectionChanged = 1;
    }
    return RefreshSlotRegisters(this);
}

void ArrayScroller::ScrollVertical(int direction) {
    ScrollVerticalRegisters(direction);
}

unsigned ArrayScroller::ScrollVerticalWithReply(int direction) {
    return ScrollVerticalRegisters(direction);
}

void NFS_THISCALL ArrayScroller::SelectDatumStorage(
    ArrayScroller* owner, void* datum, unsigned first) {
    void* const capturedDatum = *reinterpret_cast<void* const volatile*>(&datum);
    owner->SelectDatumBorrowed(capturedDatum, &first);
}

void NFS_THISCALL ArrayScroller::AppendDatumStorage(ArrayScroller* owner, void* datum) {
    void* const capturedDatum = *reinterpret_cast<void* const volatile*>(&datum);
    owner->AppendDatum(capturedDatum);
}

unsigned NFS_THISCALL ArrayScroller::ScrollVerticalStorage(ArrayScroller* owner, int direction) {
    return owner->ScrollVerticalBorrowed(&direction);
}

unsigned NFS_THISCALL ArrayScroller::ScrollDownStorage(ArrayScroller* owner) {
    return owner->ScrollVerticalWithReply(1);
}

unsigned NFS_THISCALL ArrayScroller::ScrollUpStorage(ArrayScroller* owner) {
    return owner->ScrollVerticalWithReply(-1);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00593250, nfs::frontend::ArrayScroller::SelectDatumStorage);
NFS_DIAGNOSTIC_CODE(0x00593250, nfs::frontend::ArrayScroller::SelectDatumStorage);
NFS_BIND_CODE(0x0059bd30, nfs::frontend::ArrayScroller::AppendDatumStorage);
NFS_DIAGNOSTIC_CODE(0x0059bd30, nfs::frontend::ArrayScroller::AppendDatumStorage);
NFS_BIND_CODE(0x0059bd70, nfs::frontend::ArrayScroller::ScrollVerticalStorage);
NFS_DIAGNOSTIC_CODE(0x0059bd70, nfs::frontend::ArrayScroller::ScrollVerticalStorage);
NFS_BIND_CODE(0x00510630, nfs::frontend::ArrayScroller::ScrollDownStorage);
NFS_DIAGNOSTIC_CODE(0x00510630, nfs::frontend::ArrayScroller::ScrollDownStorage);
NFS_BIND_CODE(0x0059d440, nfs::frontend::ArrayScroller::ScrollUpStorage);
NFS_DIAGNOSTIC_CODE(0x0059d440, nfs::frontend::ArrayScroller::ScrollUpStorage);
