#include "game/frontend/widgets/array_scroller.h"

#include "core/opaque.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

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

// The physical cdecl provider has a void subject API. Preserve its incoming
// registers and capture its raw EAX at the CALL, without a C++ return cast.
__attribute__((naked)) unsigned LanguageHashRegisterWord(void*, unsigned, unsigned) {
    __asm__ volatile(
        "mov 0x4(%%esp), %%edx\n\t"
        "mov 0x8(%%esp), %%ecx\n\t"
        "mov 0xc(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        "push %%ecx\n\t"
        "push %%edx\n\t"
        "call " NFS_ASM_CODE(5394976) "\n\t"  // 0x00525220
        NFS_THUNK_DROP_3
        "ret"
        :::);
    __builtin_unreachable();
}

}  // namespace

int ArrayScroller::Remainder(int value, int divisor) {
    int quotient;
    int remainder;
    // Retain native signed IDIV traps and the signed remainder.
    asm volatile("cltd; idivl %3"
                 : "=a"(quotient), "=&d"(remainder)
                 : "0"(value), "rm"(divisor)
                 : "cc");
    return remainder;
}

// The callback's raw word is an ABI result, not a pointer-valued subject API.
unsigned NFS_THISCALL InvokeArrayScrollerRefresh(void*) __attribute__((naked));
unsigned NFS_THISCALL InvokeArrayScrollerRefresh(void*) {
    __asm__ volatile(
        "mov (%%ecx), %%eax\n\t"
        "call *0x8(%%eax)\n\t"
        "ret"
        :::);
    __builtin_unreachable();
}

unsigned ArrayScroller::RefreshSlotRegisters(ArrayScroller* owner) {
    return InvokeArrayScrollerRefresh(owner);
}

unsigned ArrayScroller::RefreshRegisters() {
    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    for (int index = 0; index < Count(&rows); index = Add(index, 1)) {
        const int position = Add(fields->firstVisible, index);
        void* const datum = Datum(&data, position);
        void* const row = Datum(&rows, index);
        if (row == nullptr) {
            continue;
        }

        // Native SETE changes DL only; the callback receives the remaining
        // selected-pointer bits in the upper three bytes of this word.
        const unsigned selectionWord =
            reinterpret_cast<unsigned>(fields->selected);
        void* const table = Field<void*>(Opaque(row), 0);
        const unsigned flagWord = (selectionWord & 0xffffff00u) |
            static_cast<unsigned>(selectionWord == reinterpret_cast<unsigned>(datum));
        using Show = void NFS_THISCALL(void*, void*, unsigned);
        auto* const show = reinterpret_cast<Show*>(Field<void*>(table, 4));
        show(row, datum, flagWord);
    }

    void* const selection = fields->selected;
    if (selection == nullptr) {
        return 0;
    }
    const unsigned hash = Field<unsigned>(selection, 0x10);
    const unsigned objectHash = fields->languageHash;
    void* const package = fields->packageName;
    return LanguageHashRegisterWord(package, objectHash, hash);
}

void ArrayScroller::Refresh() {
    RefreshRegisters();
}

unsigned ArrayScroller::RefreshWithReply() {
    return RefreshRegisters();
}

unsigned ArrayScroller::ScrollHorizontalRegisters(unsigned stepWord) {
    return ScrollHorizontalBorrowed(&stepWord);
}

unsigned ArrayScroller::ScrollHorizontalBorrowed(const volatile unsigned* stepCell) {
    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    if (Count(&data) == 0) {
        return 0;
    }

    void* node = fields->selected;
    const int index = Subtract(Count(&data, Hook(node)), 1);
    const unsigned stepWord = *stepCell;
    int target = index;
    if (stepWord == 0xffffffffu) {
        const int period = fields->columnStride;
        target = Subtract(index, 1);
        if (Remainder(index, period) == 0) {
            target = Add(target, period);
        }
        if (target >= Count(&data)) {
            target = Subtract(Count(&data), 1);
        }
    } else if (stepWord == 1u) {
        const int period = fields->columnStride;
        target = Add(index, 1);
        if (Remainder(target, period) == 0) {
            target = Subtract(target, period);
        }
        if (target >= Count(&data)) {
            target = Subtract(target, Remainder(target, fields->columnStride));
        }
    }

    if (index < target) {
        if (target < Count(&data)) {
            for (int left = Subtract(target, index); left != 0;
                 left = Subtract(left, 1)) {
                node = Record(Field<void*>(Opaque(node), 4));
            }
        }
    } else if (index > target && target >= 0) {
        for (int left = Subtract(index, target); left != 0;
             left = Subtract(left, 1)) {
            node = Record(Field<void*>(Opaque(node), 8));
        }
    }

    if (node != fields->selected) {
        const int first = fields->firstVisible;
        const int period = fields->columnStride;
        const int count = fields->visibleCount;
        int offset = first;
        if (target < first) {
            offset = Multiply(Divide(target, period), period);
        } else if (target > Add(first, Multiply(count, period))) {
            offset = Multiply(Add(Subtract(Divide(target, period), count), 1), period);
        }
        SelectDatum(node, static_cast<unsigned>(offset));
        fields->selectionChanged = 1;
    }
    return RefreshSlotRegisters(this);
}

void ArrayScroller::ScrollHorizontal(int direction) {
    ScrollHorizontalRegisters(static_cast<unsigned>(direction));
}

unsigned ArrayScroller::ScrollHorizontalWithReply(unsigned stepWord) {
    return ScrollHorizontalRegisters(stepWord);
}

void ArrayScroller::ScrollToIndex(int index) {
    ScrollToIndexBorrowed(&index);
}

void ArrayScroller::ScrollToIndexBorrowed(const volatile int* indexCell) {
    if (Count(&data) == 0) {
        UpdateScrollBar();
    }
    const int total = Count(&data);
    const int index = *indexCell;
    if (index >= total) {
        return;
    }

    auto* const fields = static_cast<volatile ArrayScroller*>(this);
    const int count = fields->visibleCount;
    const int stride = fields->columnStride;
    const int span = Multiply(count, stride);
    int offset = 0;
    if (index > Subtract(span, 1)) {
        const int step = fields->columnStride;
        offset = Divide(Add(Subtract(Multiply(Divide(index, step), step), span), 1), step);
        offset = Multiply(Add(offset, 1), step);
        if (step == 1) {
            offset = Subtract(offset, 1);
        }
    }
    void* const row = Datum(&data, index);
    SelectDatum(row, static_cast<unsigned>(offset));
    UpdateScrollBar();
}

unsigned NFS_THISCALL ArrayScroller::RefreshStorage(ArrayScroller* owner) {
    return owner->RefreshRegisters();
}

unsigned NFS_THISCALL ArrayScroller::ScrollHorizontalStorage(
    ArrayScroller* owner, unsigned stepWord) {
    return owner->ScrollHorizontalBorrowed(&stepWord);
}

void NFS_THISCALL ArrayScroller::ScrollToIndexStorage(ArrayScroller* owner, int index) {
    owner->ScrollToIndexBorrowed(&index);
}

unsigned NFS_THISCALL ArrayScroller::ScrollLeftStorage(ArrayScroller* owner) {
    return owner->ScrollHorizontalWithReply(0xffffffffu);
}

unsigned NFS_THISCALL ArrayScroller::ScrollRightStorage(ArrayScroller* owner) {
    return owner->ScrollHorizontalWithReply(1u);
}
}  // namespace nfs::frontend

NFS_BIND_CODE(0x005931b0, nfs::frontend::ArrayScroller::RefreshStorage);
NFS_DIAGNOSTIC_CODE(0x005931b0, nfs::frontend::ArrayScroller::RefreshStorage);
NFS_BIND_CODE(0x00593910, nfs::frontend::ArrayScroller::RefreshStorage);
NFS_DIAGNOSTIC_CODE(0x00593910, nfs::frontend::ArrayScroller::RefreshStorage);
NFS_BIND_CODE(0x005932c0, nfs::frontend::ArrayScroller::ScrollHorizontalStorage);
NFS_DIAGNOSTIC_CODE(0x005932c0, nfs::frontend::ArrayScroller::ScrollHorizontalStorage);
NFS_BIND_CODE(0x00593560, nfs::frontend::ArrayScroller::ScrollToIndexStorage);
NFS_DIAGNOSTIC_CODE(0x00593560, nfs::frontend::ArrayScroller::ScrollToIndexStorage);
NFS_BIND_CODE(0x00594a60, nfs::frontend::ArrayScroller::ScrollLeftStorage);
NFS_DIAGNOSTIC_CODE(0x00594a60, nfs::frontend::ArrayScroller::ScrollLeftStorage);
NFS_BIND_CODE(0x00594a70, nfs::frontend::ArrayScroller::ScrollRightStorage);
NFS_DIAGNOSTIC_CODE(0x00594a70, nfs::frontend::ArrayScroller::ScrollRightStorage);
