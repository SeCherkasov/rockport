#include "game/frontend/widgets/array_scroller.h"
#include "game/frontend/packages/fepackage.h"

#include "core/original.h"
#include "core/hook.h"

namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void*, const void*);
void* NFS_THISCALL RingNodeAt_45d380(void*, unsigned);
}  // namespace nfs::stl

namespace nfs::frontend {
int ArrayScroller::Count(void* ring, const void* hook) {
    return std::bit_cast<int>(stl::RingPositionOf(ring, hook));
}

int ArrayScroller::Divide(int value, int divisor) {
    int quotient;
    int remainder;
    // Keep native signed IDIV, including divide-by-zero and MIN/-1 traps.
    asm volatile("cltd; idivl %3"
                 : "=a"(quotient), "=&d"(remainder)
                 : "0"(value), "rm"(divisor)
                 : "cc");
    return quotient;
}

void* ArrayScroller::Datum(void* ring, int index) {
    if (index >= Count(ring)) {
        return nullptr;
    }
    void* const node = stl::RingNodeAt_45d380(ring, static_cast<unsigned>(index));
    if (node == nullptr) {
        return nullptr;
    }
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(node) - 4u);
}

void* ArrayScroller::DatumAt(int index) {
    return DatumAtBorrowed(&index);
}

void* ArrayScroller::DatumAtBorrowed(const volatile int* indexCell) {
    const int count = Count(&data);
    const int index = *indexCell;
    if (index >= count) return nullptr;
    void* const node = stl::RingNodeAt_45d380(&data, static_cast<unsigned>(index));
    if (node == nullptr) return nullptr;
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(node) - 4u);
}

int ArrayScroller::SelectedIndex() {
    void* const datum = static_cast<volatile ArrayScroller*>(this)->selected;
    const void* const hook = datum == nullptr ? nullptr :
        reinterpret_cast<const void*>(reinterpret_cast<unsigned>(datum) + 4u);
    return Subtract(Count(&data, hook), 1);
}

int ArrayScroller::SnapWindow(int value, int start) {
    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    const int stride = fields->columnStride;
    const int count = fields->visibleCount;
    if (value < start) {
        return Multiply(Divide(value, stride), stride);
    }
    if (value <= Add(start, Multiply(count, stride))) {
        return start;
    }
    return Multiply(Add(Subtract(Divide(value, stride), count), 1), stride);
}

__attribute__((noipa)) void ArrayScroller::UpdateScrollBar() {
    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    const int kept = fields->visibleCount;
    const int stride = fields->columnStride;
    const int total = Divide(Subtract(Count(&data), 1), stride);
    const int again = fields->columnStride;
    const int first = Add(Divide(fields->firstVisible, again), 1);
    void* const datum = fields->selected;
    const void* const hook = datum == nullptr ? nullptr :
        reinterpret_cast<const void*>(reinterpret_cast<unsigned>(datum) + 4u);
    const int selectedRow = Add(Divide(Subtract(Count(&data, hook), 1), again), 1);
    scrollbar.Update(kept, Add(total, 1), first, selectedRow);
}

void ArrayScroller::ScrollWindow(int direction) {
    ScrollWindowBorrowed(&direction);
}

void ArrayScroller::ScrollWindowBorrowed(const volatile int* directionCell) {
    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    if (fields->rows.next == &rows || fields->data.next == &data) {
        return;
    }
    const int direction = *directionCell;
    int offset = fields->firstVisible;
    if (direction == -1) {
        if (offset > 0) {
            offset = Subtract(offset, fields->columnStride);
        }
    } else if (direction == 1) {
        const int total = Count(&data);
        const int stride = fields->columnStride;
        const int last = Add(Subtract(Divide(Subtract(total, 1), stride),
                                      fields->visibleCount), 1);
        if (Divide(offset, stride) < last) {
            offset = Add(offset, stride);
        }
    }
    if (offset == fields->firstVisible) {
        return;
    }
    void* const datum = fields->selected;
    fields->firstVisible = offset;
    const void* const hook = datum == nullptr ? nullptr :
        reinterpret_cast<const void*>(reinterpret_cast<unsigned>(datum) + 4u);
    const int reached = Subtract(Count(&data, hook), 1);
    const int first = fields->firstVisible;
    if (reached >= first) {
        const int index = SelectedIndex();
        const int count = fields->visibleCount;
        const int span = Add(Multiply(count, fields->columnStride), first);
        if (index < span) {
            const int snapped = SnapWindow(SelectedIndex(), first);
            SelectDatum(fields->selected, static_cast<unsigned>(snapped));
            return;
        }
    }
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(fields->packageName), 0x06745352u, 0x0016a259u, 1);
}

void NFS_THISCALL ArrayScroller::UpdateScrollBarStorage(ArrayScroller* owner) {
    owner->UpdateScrollBar();
}

void NFS_THISCALL ArrayScroller::ScrollWindowStorage(ArrayScroller* owner, int direction) {
    owner->ScrollWindowBorrowed(&direction);
}

int NFS_THISCALL ArrayScroller::SelectedIndexStorage(ArrayScroller* owner) {
    return owner->SelectedIndex();
}

int NFS_THISCALL ArrayScroller::SnapWindowStorage(ArrayScroller* owner, int value, int start) {
    const int capturedStart = *reinterpret_cast<const volatile int*>(&start);
    const int capturedValue = *reinterpret_cast<const volatile int*>(&value);
    return owner->SnapWindow(capturedValue, capturedStart);
}

void* NFS_THISCALL ArrayScroller::DatumAtStorage(ArrayScroller* owner, int index) {
    return owner->DatumAtBorrowed(&index);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x00593410, nfs::frontend::ArrayScroller::UpdateScrollBarStorage);
NFS_DIAGNOSTIC_CODE(0x00593410, nfs::frontend::ArrayScroller::UpdateScrollBarStorage);
NFS_BIND_CODE(0x00593480, nfs::frontend::ArrayScroller::ScrollWindowStorage);
NFS_DIAGNOSTIC_CODE(0x00593480, nfs::frontend::ArrayScroller::ScrollWindowStorage);
NFS_BIND_CODE(0x00510680, nfs::frontend::ArrayScroller::SelectedIndexStorage);
NFS_DIAGNOSTIC_CODE(0x00510680, nfs::frontend::ArrayScroller::SelectedIndexStorage);
NFS_BIND_CODE(0x00573bc0, nfs::frontend::ArrayScroller::SnapWindowStorage);
NFS_DIAGNOSTIC_CODE(0x00573bc0, nfs::frontend::ArrayScroller::SnapWindowStorage);
NFS_BIND_CODE(0x00588250, nfs::frontend::ArrayScroller::DatumAtStorage);
NFS_DIAGNOSTIC_CODE(0x00588250, nfs::frontend::ArrayScroller::DatumAtStorage);
