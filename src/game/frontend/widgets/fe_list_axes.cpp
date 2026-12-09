#include "game/frontend/widgets/fe_list.h"
#include "core/original.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::frontend {
namespace {
using AxisEntry = FEList::AxisEntry;
using Word __attribute__((may_alias)) = unsigned;

volatile AxisEntry* Entry(AxisEntry* base, unsigned index) {
    return reinterpret_cast<volatile AxisEntry*>(
        reinterpret_cast<unsigned>(base) + index * 12u);
}

float ReadFloat(const volatile unsigned& word) {
    const unsigned bits = word;
    return std::bit_cast<float>(bits);
}

unsigned char LowFlags(const volatile FEList* fields) {
    return *reinterpret_cast<const volatile unsigned char*>(&fields->flags);
}

float Zero() {
    return *reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatZero));
}

void StoreFloat(volatile unsigned& word, long double value) {
    word = std::bit_cast<unsigned>(static_cast<float>(value));
}

template <unsigned FEList::*Index, AxisEntry* FEList::*Table,
          unsigned FEList::*Count>
void SetAxisSize(volatile FEList* fields, const volatile unsigned& sizeArgument) {
    const unsigned first = fields->*Index;
    const unsigned initialSizeWord = sizeArgument;
    const float size = std::bit_cast<float>(initialSizeWord);
    AxisEntry* const table = fields->*Table;
    long double running = static_cast<long double>(size) +
                          ReadFloat(Entry(table, first)->positionWord);
    // Keep the native extended sum before the fresh argument read and store.
    asm volatile("" : "+t"(running) : : "memory");
    const unsigned sizeWord = sizeArgument;
    Entry(table, first)->sizeWord = sizeWord;
    for (unsigned index = fields->*Index + 1u; index < fields->*Count; ++index) {
        auto* const entry = Entry(fields->*Table, index);
        StoreFloat(entry->positionWord, running);
        running += ReadFloat(entry->sizeWord);
    }
}

template <unsigned FEList::*Count, AxisEntry* FEList::*Table,
          unsigned FEList::*Scroll, unsigned Flag>
int Locate(volatile FEList* fields) {
    const unsigned count = fields->*Count;
    const unsigned last = count - 1u;
    unsigned index = 0;
    if (last != 0) {
        AxisEntry* const table = fields->*Table;
        do {
            const float position = ReadFloat(Entry(table, index + 1u)->positionWord);
            const float edge = ReadFloat(fields->*Scroll);
            if (!(position <= edge)) {
                return std::bit_cast<int>(index);
            }
            ++index;
        } while (index < last);
    }
    if ((LowFlags(fields) & Flag) == 0) {
        return std::bit_cast<int>(index);
    }
    AxisEntry* const table = fields->*Table;
    long double slack =
        static_cast<long double>(ReadFloat(Entry(table, index)->positionWord)) +
        ReadFloat(Entry(table, index)->sizeWord);
    AxisEntry* const backwardTable = fields->*Table;
    slack -= ReadFloat(fields->*Scroll);
    slack -= ReadFloat(Entry(backwardTable, index)->sizeWord);
    for (unsigned steps = 0; !(slack <= Zero());) {
        if (index == 0) {
            index = count;
        }
        --index;
        ++steps;
        if (steps >= count) {
            return 0;
        }
        slack -= ReadFloat(Entry(backwardTable, index)->sizeWord);
    }
    return std::bit_cast<int>(index);
}

template <unsigned FEList::*Count, AxisEntry* FEList::*Table,
          unsigned FEList::*Viewport, unsigned FEList::*Scroll, unsigned Flag>
unsigned Fit(volatile FEList* fields, unsigned index) {
    AxisEntry* const table = fields->*Table;
    long double sum =
        static_cast<long double>(ReadFloat(Entry(table, index)->positionWord)) +
        ReadFloat(Entry(table, index)->sizeWord);
    const unsigned char flags = LowFlags(fields);
    sum -= ReadFloat(fields->*Scroll);
    if ((flags & Flag) == 0) {
        const unsigned end = fields->*Count;
        for (; index < end; ++index) {
            if (sum >= ReadFloat(fields->*Viewport)) {
                break;
            }
            sum += ReadFloat(Entry(table, index)->sizeWord);
        }
        return index < end ? index + 1u : index;
    }
    const float extent = ReadFloat(fields->*Viewport);
    if (sum >= extent) {
        return index + 1u;
    }
    const unsigned count = fields->*Count;
    const unsigned start = index;
    unsigned cell = index;
    do {
        ++index;
        ++cell;
        if (cell >= count) {
            cell = 0;
        }
        sum += ReadFloat(Entry(table, cell)->sizeWord);
        if (cell == start) {
            break;
        }
    } while (!(sum >= extent));
    return index + 1u;
}
}  // namespace

FEList::Cell* FEList::CurrentCell() {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned row = fields->currentRow;
    const unsigned columns = fields->columnCount;
    const unsigned index = row * columns + fields->currentColumn;
    return reinterpret_cast<Cell*>(
        reinterpret_cast<unsigned>(fields->cells) + index * 0x30u);
}

FEList::AxisEntry* FEList::CurrentColumn() {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned index = fields->currentColumn;
    AxisEntry* const base = fields->columns;
    return const_cast<AxisEntry*>(Entry(base, index));
}

FEList::AxisEntry* FEList::CurrentRow() {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned index = fields->currentRow;
    AxisEntry* const base = fields->rows;
    return const_cast<AxisEntry*>(Entry(base, index));
}

void FEList::SetCurrentColumn(unsigned index) {
    SetCurrentColumnBorrowed(index);
}

void FEList::SetCurrentColumnBorrowed(const volatile unsigned& indexArgument) {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned count = fields->columnCount;
    if (count == 0) {
        fields->currentColumn = 0;
        return;
    }
    const unsigned index = indexArgument;
    fields->currentColumn = index < count ? index : count - 1u;
}

void FEList::SetCurrentRow(unsigned index) {
    SetCurrentRowBorrowed(index);
}

void FEList::SetCurrentRowBorrowed(const volatile unsigned& indexArgument) {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned count = fields->rowCount;
    if (count == 0) {
        fields->currentRow = 0;
        return;
    }
    const unsigned index = indexArgument;
    fields->currentRow = index < count ? index : count - 1u;
}

void FEList::SetColumnSize(unsigned sizeWord) {
    SetColumnSizeBorrowed(sizeWord);
}

void FEList::SetColumnSizeBorrowed(const volatile unsigned& sizeWord) {
    SetAxisSize<&FEList::currentColumn, &FEList::columns, &FEList::columnCount>(
        static_cast<volatile FEList*>(this), sizeWord);
}

void FEList::SetRowSize(unsigned sizeWord) {
    SetRowSizeBorrowed(sizeWord);
}

void FEList::SetRowSizeBorrowed(const volatile unsigned& sizeWord) {
    SetAxisSize<&FEList::currentRow, &FEList::rows, &FEList::rowCount>(
        static_cast<volatile FEList*>(this), sizeWord);
}

void FEList::StepRowFirst() {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned row = fields->currentRow;
    const unsigned rows = fields->rowCount;
    fields->currentRow = row + 1u;
    if (row + 1u < rows) {
        return;
    }
    const unsigned column = fields->currentColumn;
    const unsigned columns = fields->columnCount;
    fields->currentRow = 0;
    fields->currentColumn = column + 1u;
    if (column + 1u < columns) {
        return;
    }
    fields->currentColumn = 0;
}

void FEList::StepColumnFirst() {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned column = fields->currentColumn;
    const unsigned columns = fields->columnCount;
    fields->currentColumn = column + 1u;
    if (column + 1u < columns) {
        return;
    }
    const unsigned row = fields->currentRow;
    const unsigned rows = fields->rowCount;
    fields->currentColumn = 0;
    fields->currentRow = row + 1u;
    if (row + 1u < rows) {
        return;
    }
    fields->currentRow = 0;
}

int FEList::LocateColumn() {
    return Locate<&FEList::columnCount, &FEList::columns, &FEList::scrollXWord, 8u>(
        static_cast<volatile FEList*>(this));
}

int FEList::LocateRow() {
    return Locate<&FEList::rowCount, &FEList::rows, &FEList::scrollYWord, 0x10u>(
        static_cast<volatile FEList*>(this));
}

unsigned FEList::FitColumns() {
    const unsigned index = static_cast<unsigned>(LocateColumn());
    return Fit<&FEList::columnCount, &FEList::columns, &FEList::viewportWidthWord,
               &FEList::scrollXWord, 8u>(static_cast<volatile FEList*>(this), index);
}

unsigned FEList::FitRows() {
    const unsigned index = static_cast<unsigned>(LocateRow());
    return Fit<&FEList::rowCount, &FEList::rows, &FEList::viewportHeightWord,
               &FEList::scrollYWord, 0x10u>(static_cast<volatile FEList*>(this), index);
}

void FEList::RebuildAxes() {
    auto* const fields = static_cast<volatile FEList*>(this);
    unsigned at = reinterpret_cast<unsigned>(fields->columns);
    long double running = Zero();
    unsigned end = fields->columnCount;
    for (unsigned index = 0; index < end; ++index) {
        auto* const entry = reinterpret_cast<volatile AxisEntry*>(at);
        StoreFloat(entry->positionWord, running);
        end = fields->columnCount;
        running += ReadFloat(entry->sizeWord);
        at += 12u;
    }
    end = fields->rowCount;
    at = reinterpret_cast<unsigned>(fields->rows);
    running = Zero();
    for (unsigned index = 0; index < end; ++index) {
        auto* const entry = reinterpret_cast<volatile AxisEntry*>(at);
        StoreFloat(entry->positionWord, running);
        end = fields->rowCount;
        running += ReadFloat(entry->sizeWord);
        at += 12u;
    }
}

void FEList::SetFlag4(bool clear) {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned flags = fields->flags;
    fields->flags = clear ? flags & ~4u : flags | 4u;
}

FEList::Cell* NFS_THISCALL FEList::CurrentCellStorage(FEList* list) {
    return list->CurrentCell();
}
FEList::AxisEntry* NFS_THISCALL FEList::CurrentColumnStorage(FEList* list) {
    return list->CurrentColumn();
}
FEList::AxisEntry* NFS_THISCALL FEList::CurrentRowStorage(FEList* list) {
    return list->CurrentRow();
}

void NFS_THISCALL FEList::SetCurrentColumnStorage(FEList* list, unsigned index) {
    list->SetCurrentColumnBorrowed(index);
}

void NFS_THISCALL FEList::SetCurrentRowStorage(FEList* list, unsigned index) {
    list->SetCurrentRowBorrowed(index);
}

void NFS_THISCALL FEList::SetColumnSizeStorage(FEList* list, float size) {
    list->SetColumnSizeBorrowed(*reinterpret_cast<const volatile Word*>(&size));
}

void NFS_THISCALL FEList::SetRowSizeStorage(FEList* list, float size) {
    list->SetRowSizeBorrowed(*reinterpret_cast<const volatile Word*>(&size));
}

void NFS_THISCALL FEList::StepRowFirstStorage(FEList* list) {
    list->StepRowFirst();
}

void NFS_THISCALL FEList::StepColumnFirstStorage(FEList* list) {
    list->StepColumnFirst();
}

int NFS_THISCALL FEList::LocateColumnPreservingBody(FEList* list) {
    return list->LocateColumn();
}

int NFS_THISCALL FEList::LocateColumnStorage(FEList*) {
    // Native callers retain the receiver in ECX across this query.
    __asm__ volatile("push %%ecx\n\t"
                     ".cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\t"
                     "pop %%ecx\n\t"
                     ".cfi_adjust_cfa_offset -4\n\t"
                     "ret\n\t"
                     :: "i"(&FEList::LocateColumnPreservingBody));
    __builtin_unreachable();
}

int NFS_THISCALL FEList::LocateRowPreservingBody(FEList* list) {
    return list->LocateRow();
}

int NFS_THISCALL FEList::LocateRowStorage(FEList*) {
    // Native callers retain the receiver in ECX across this query.
    __asm__ volatile("push %%ecx\n\t"
                     ".cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\t"
                     "pop %%ecx\n\t"
                     ".cfi_adjust_cfa_offset -4\n\t"
                     "ret\n\t"
                     :: "i"(&FEList::LocateRowPreservingBody));
    __builtin_unreachable();
}

unsigned NFS_THISCALL FEList::FitColumnsPreservingBody(FEList* list) {
    return list->FitColumns();
}

unsigned NFS_THISCALL FEList::FitColumnsStorage(FEList*) {
    // Native callers retain the receiver in ECX across this query.
    __asm__ volatile("push %%ecx\n\t"
                     ".cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\t"
                     "pop %%ecx\n\t"
                     ".cfi_adjust_cfa_offset -4\n\t"
                     "ret\n\t"
                     :: "i"(&FEList::FitColumnsPreservingBody));
    __builtin_unreachable();
}

unsigned NFS_THISCALL FEList::FitRowsPreservingBody(FEList* list) {
    return list->FitRows();
}

unsigned NFS_THISCALL FEList::FitRowsStorage(FEList*) {
    // Native callers retain the receiver in ECX across this query.
    __asm__ volatile("push %%ecx\n\t"
                     ".cfi_adjust_cfa_offset 4\n\t"
                     "call %P0\n\t"
                     "pop %%ecx\n\t"
                     ".cfi_adjust_cfa_offset -4\n\t"
                     "ret\n\t"
                     :: "i"(&FEList::FitRowsPreservingBody));
    __builtin_unreachable();
}

void NFS_THISCALL FEList::RebuildAxesStorage(FEList* list) {
    list->RebuildAxes();
}

void NFS_THISCALL FEList::SetFlag4Storage(FEList* list, unsigned packet) {
    const unsigned char low =
        *reinterpret_cast<const volatile unsigned char*>(&packet);
    list->SetFlag4(low != 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005adbb0, nfs::frontend::FEList::CurrentCellStorage);
NFS_DIAGNOSTIC_CODE(0x005adbb0, nfs::frontend::FEList::CurrentCellStorage);
NFS_BIND_CODE(0x005adbd0, nfs::frontend::FEList::CurrentColumnStorage);
NFS_DIAGNOSTIC_CODE(0x005adbd0, nfs::frontend::FEList::CurrentColumnStorage);
NFS_BIND_CODE(0x005adbe0, nfs::frontend::FEList::CurrentRowStorage);
NFS_DIAGNOSTIC_CODE(0x005adbe0, nfs::frontend::FEList::CurrentRowStorage);
NFS_BIND_CODE(0x005adaf0, nfs::frontend::FEList::SetCurrentColumnStorage);
NFS_DIAGNOSTIC_CODE(0x005adaf0, nfs::frontend::FEList::SetCurrentColumnStorage);
NFS_BIND_CODE(0x005adb20, nfs::frontend::FEList::SetCurrentRowStorage);
NFS_DIAGNOSTIC_CODE(0x005adb20, nfs::frontend::FEList::SetCurrentRowStorage);
NFS_BIND_CODE(0x005af3c0, nfs::frontend::FEList::SetColumnSizeStorage);
NFS_DIAGNOSTIC_CODE(0x005af3c0, nfs::frontend::FEList::SetColumnSizeStorage);
NFS_BIND_CODE(0x005af410, nfs::frontend::FEList::SetRowSizeStorage);
NFS_DIAGNOSTIC_CODE(0x005af410, nfs::frontend::FEList::SetRowSizeStorage);
NFS_BIND_CODE(0x005af4b0, nfs::frontend::FEList::StepRowFirstStorage);
NFS_DIAGNOSTIC_CODE(0x005af4b0, nfs::frontend::FEList::StepRowFirstStorage);
NFS_BIND_CODE(0x005af4f0, nfs::frontend::FEList::StepColumnFirstStorage);
NFS_DIAGNOSTIC_CODE(0x005af4f0, nfs::frontend::FEList::StepColumnFirstStorage);
NFS_BIND_CODE(0x005af530, nfs::frontend::FEList::LocateColumnStorage);
NFS_DIAGNOSTIC_CODE(0x005af530, nfs::frontend::FEList::LocateColumnStorage);
NFS_BIND_CODE(0x005af5d0, nfs::frontend::FEList::LocateRowStorage);
NFS_DIAGNOSTIC_CODE(0x005af5d0, nfs::frontend::FEList::LocateRowStorage);
NFS_BIND_CODE(0x005af670, nfs::frontend::FEList::FitColumnsStorage);
NFS_DIAGNOSTIC_CODE(0x005af670, nfs::frontend::FEList::FitColumnsStorage);
NFS_BIND_CODE(0x005af770, nfs::frontend::FEList::FitRowsStorage);
NFS_DIAGNOSTIC_CODE(0x005af770, nfs::frontend::FEList::FitRowsStorage);
NFS_BIND_CODE(0x005af9c0, nfs::frontend::FEList::RebuildAxesStorage);
NFS_DIAGNOSTIC_CODE(0x005af9c0, nfs::frontend::FEList::RebuildAxesStorage);
NFS_BIND_CODE(0x005af870, nfs::frontend::FEList::SetFlag4Storage);
NFS_DIAGNOSTIC_CODE(0x005af870, nfs::frontend::FEList::SetFlag4Storage);
