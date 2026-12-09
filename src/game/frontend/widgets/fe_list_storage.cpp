#include "game/array/element_lifetime.h"
#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/fe_list.h"
#include "core/original.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"

#include <bit>

namespace nfs::frontend {
void InitRecords_5af890(void* records, unsigned count);

namespace {
using Word __attribute__((may_alias)) = unsigned;

void* Offset(const void* base, unsigned bytes) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + bytes);
}

void ConstructCells(void* cells, unsigned count) {
    if (cells != nullptr) {
        ::nfs::array::ForEachStridedElement(
            cells, 0x30u, std::bit_cast<int>(count),
            CodeAddress<::nfs::array::ElementLifetimeCallback*>(0x005ada60u));
    }
}
}  // namespace

struct FEList::StorageContext {
    FEList* list;
    unsigned columns;
    unsigned rows;
    const volatile unsigned* columnArgument = nullptr;
    const volatile unsigned* rowArgument = nullptr;
    volatile unsigned* allocationArgument = nullptr;
    void* block = nullptr;
    volatile bool armed = false;
};

void FEList::UnwindStorage(void* payload) {
    auto& context = *static_cast<StorageContext*>(payload);
    if (context.armed) {
        context.armed = false;
        void* const block = context.allocationArgument != nullptr
            ? reinterpret_cast<void*>(*context.allocationArgument)
            : context.block;
        ::nfs::memory::runtime::Release(block);
    }
}

// Native forward DWORD copies precede the byte remainder, even on overlap.
void FEList::CopyBytes(void* destination, const void* source, unsigned bytes) {
    unsigned into = reinterpret_cast<unsigned>(destination);
    unsigned from = reinterpret_cast<unsigned>(source);
    for (unsigned words = bytes >> 2; words != 0; --words) {
        const unsigned value = *reinterpret_cast<const volatile Word*>(from);
        *reinterpret_cast<volatile Word*>(into) = value;
        from += 4u;
        into += 4u;
    }
    for (unsigned tail = bytes & 3u; tail != 0; --tail) {
        const unsigned char value =
            *reinterpret_cast<const volatile unsigned char*>(from);
        *reinterpret_cast<volatile unsigned char*>(into) = value;
        ++from;
        ++into;
    }
}

void FEList::ZeroBytes(void* destination, unsigned bytes) {
    unsigned into = reinterpret_cast<unsigned>(destination);
    for (unsigned words = bytes >> 2; words != 0; --words) {
        *reinterpret_cast<volatile Word*>(into) = 0;
        into += 4u;
    }
    for (unsigned tail = bytes & 3u; tail != 0; --tail) {
        *reinterpret_cast<volatile unsigned char*>(into) = 0;
        ++into;
    }
}

void FEList::SetSizeBody(void* payload) {
    auto& context = *static_cast<StorageContext*>(payload);
    auto* const fields = static_cast<volatile FEList*>(context.list);
    const unsigned flags = fields->flags;
    if ((flags & 1u) != 0) {
        context.list->ResizeColumns(*context.columnArgument);
        context.list->ResizeRows(*context.rowArgument);
        return;
    }
    context.columns = *context.columnArgument;
    fields->flags = flags | 1u;
    if (context.columns != 0) {
        const unsigned bytes = context.columns * 12u;
        fields->columnCount = context.columns;
        auto* const table = static_cast<AxisEntry*>(
            memory::runtime::Allocate(bytes));
        fields->columns = table;
        ZeroBytes(table, bytes);
    }
    // The native row argument is first read after the column allocation/zeroing.
    context.rows = *context.rowArgument;
    if (context.rows != 0) {
        const unsigned bytes = context.rows * 12u;
        fields->rowCount = context.rows;
        auto* const table = static_cast<AxisEntry*>(
            memory::runtime::Allocate(bytes));
        fields->rows = table;
        ZeroBytes(table, bytes);
    }
    const unsigned count = context.columns * context.rows;
    if (count == 0) {
        return;
    }
    context.block = memory::runtime::Allocate(count * 0x30u);
    // S4 becomes the allocation cleanup cell after both dimensions are held.
    *context.allocationArgument = reinterpret_cast<unsigned>(context.block);
    context.armed = true;
    ConstructCells(context.block, count);
    fields->cells = static_cast<Cell*>(context.block);
    InitRecords_5af890(context.block, count);
    // State 0 covers publication and initialization through the epilogue.
    context.armed = false;
}

void FEList::ResizeColumnsBody(void* payload) {
    auto& context = *static_cast<StorageContext*>(payload);
    auto* const fields = static_cast<volatile FEList*>(context.list);
    unsigned columns = *context.columnArgument;
    if (columns == 0) {
        context.list->ReleaseColumns();
        context.list->ReleaseCells();
        return;
    }
    auto* const grown = static_cast<AxisEntry*>(
        memory::runtime::Allocate(columns * 12u));
    unsigned kept = 0;
    const unsigned had = fields->columnCount;
    if (had != 0) {
        kept = columns > had ? had : columns;
        CopyBytes(grown, fields->columns, kept * 12u);
        ::nfs::memory::runtime::Release(fields->columns);
        columns = *context.columnArgument;
    }
    const unsigned fresh = columns - kept;
    ZeroBytes(Offset(grown, kept * 12u), fresh * 12u);
    Cell* cells = nullptr;
    const unsigned total = fields->rowCount * columns;
    if (total != 0) {
        context.block = memory::runtime::Allocate(total * 0x30u);
        context.armed = true;
        ConstructCells(context.block, total);
        cells = static_cast<Cell*>(context.block);
        Cell* const old = fields->cells;
        if (old != nullptr) {
            const unsigned rows = fields->rowCount;
            if (rows != 0) {
                const unsigned stride = columns * 0x30u;
                void* head = cells;
                void* tail = Offset(cells, kept * 0x30u);
                unsigned row = 0;
                do {
                    Cell* const base = fields->cells;
                    const unsigned oldColumns = fields->columnCount;
                    void* const source = Offset(base, oldColumns * row * 0x30u);
                    // The native carry length is bytes, not a cell count.
                    CopyBytes(head, source, kept);
                    InitRecords_5af890(tail, fresh);
                    head = Offset(head, stride);
                    tail = Offset(tail, stride);
                    ++row;
                } while (row < fields->rowCount);
                // REP MOVS used ESI; native reloads the original count home here.
                columns = *context.columnArgument;
            }
            ::nfs::memory::runtime::Release(fields->cells);
        } else {
            InitRecords_5af890(cells, total);
        }
    }
    fields->columnCount = columns;
    fields->cells = cells;
    fields->columns = grown;
    context.armed = false;
}

void FEList::ResizeRowsBody(void* payload) {
    auto& context = *static_cast<StorageContext*>(payload);
    auto* const fields = static_cast<volatile FEList*>(context.list);
    unsigned rows = *context.rowArgument;
    if (rows == 0) {
        context.list->ReleaseRows();
        context.list->ReleaseCells();
        return;
    }
    auto* const grown = static_cast<AxisEntry*>(
        memory::runtime::Allocate(rows * 12u));
    unsigned kept = 0;
    const unsigned had = fields->rowCount;
    if (had != 0) {
        kept = rows > had ? had : rows;
        CopyBytes(grown, fields->rows, kept * 12u);
        ::nfs::memory::runtime::Release(fields->rows);
        rows = *context.rowArgument;
    }
    const unsigned fresh = rows - kept;
    ZeroBytes(Offset(grown, kept * 12u), fresh * 12u);
    Cell* cells = nullptr;
    const unsigned total = fields->columnCount * rows;
    if (total != 0) {
        context.block = memory::runtime::Allocate(total * 0x30u);
        context.armed = true;
        ConstructCells(context.block, total);
        cells = static_cast<Cell*>(context.block);
        Cell* const old = fields->cells;
        if (old != nullptr) {
            const unsigned columns = fields->columnCount;
            CopyBytes(cells, old, columns * kept);
            const unsigned freshColumns = fields->columnCount;
            const unsigned offset = freshColumns * kept * 0x30u;
            const unsigned count = freshColumns * fresh;
            InitRecords_5af890(Offset(cells, offset), count);
            ::nfs::memory::runtime::Release(fields->cells);
            rows = *context.rowArgument;
        } else {
            InitRecords_5af890(cells, total);
        }
    }
    fields->rowCount = rows;
    fields->rows = grown;
    fields->cells = cells;
    context.armed = false;
}

void FEList::SetSize(unsigned columns, unsigned rows) {
    SetSizeBorrowed(columns, rows);
}

void FEList::SetSizeBorrowed(volatile unsigned& columns,
                             const volatile unsigned& rows) {
    StorageContext context{this, 0, 0, &columns, &rows, &columns};
    platform::RunWithRuntimeCleanup(SetSizeBody, UnwindStorage, &context);
}

void FEList::ResizeColumns(unsigned count) {
    ResizeColumnsBorrowed(count);
}

void FEList::ResizeColumnsBorrowed(const volatile unsigned& count) {
    // This operation reads the count home but never writes it.
    StorageContext context{this, 0, 0, &count};
    platform::RunWithRuntimeCleanup(ResizeColumnsBody, UnwindStorage, &context);
}

void FEList::ResizeRows(unsigned count) {
    ResizeRowsBorrowed(count);
}

void FEList::ResizeRowsBorrowed(const volatile unsigned& count) {
    StorageContext context{this, 0, 0, nullptr, &count};
    platform::RunWithRuntimeCleanup(ResizeRowsBody, UnwindStorage, &context);
}

void FEList::ReleaseColumns() {
    auto* const fields = static_cast<volatile FEList*>(this);
    if (fields->columnCount != 0) {
        ::nfs::memory::runtime::Release(fields->columns);
        fields->columns = nullptr;
        fields->columnCount = 0;
    }
}

void FEList::ReleaseRows() {
    auto* const fields = static_cast<volatile FEList*>(this);
    if (fields->rowCount != 0) {
        ::nfs::memory::runtime::Release(fields->rows);
        fields->rows = nullptr;
        fields->rowCount = 0;
    }
}

void FEList::ReleaseCells() {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned rows = fields->rowCount;
    const unsigned count = rows * fields->columnCount;
    if (count == 0) {
        return;
    }
    unsigned offset = 0;
    for (unsigned left = count; left != 0; --left) {
        auto* const cell = static_cast<volatile Cell*>(Offset(fields->cells, offset));
        if (cell->kind == 2) {
            void* const payload = cell->payload;
            if (payload != nullptr) {
                ::nfs::memory::runtime::Release(payload);
                static_cast<volatile Cell*>(Offset(fields->cells, offset))->payload =
                    nullptr;
            }
        }
        offset += 0x30u;
    }
    ::nfs::memory::runtime::Release(fields->cells);
    fields->cells = nullptr;
}

void FEList::ReleaseGrid() {
    auto* const fields = static_cast<volatile FEList*>(this);
    const unsigned flags = fields->flags;
    if ((flags & 1u) == 0) {
        return;
    }
    fields->flags = flags & ~1u;
    ReleaseColumns();
    ReleaseRows();
    // Native clears both counts first; a zero product leaves cells untouched.
    ReleaseCells();
}

void NFS_THISCALL FEList::SetSizeStorage(FEList* list, unsigned columns, unsigned rows) {
    list->SetSizeBorrowed(columns, rows);
}

void NFS_THISCALL FEList::ResizeColumnsStorage(FEList* list, unsigned count) {
    list->ResizeColumnsBorrowed(count);
}

void NFS_THISCALL FEList::ResizeRowsStorage(FEList* list, unsigned count) {
    list->ResizeRowsBorrowed(count);
}

void NFS_THISCALL FEList::ReleaseGridStorage(FEList* list) {
    list->ReleaseGrid();
}

void NFS_THISCALL FEList::ReleaseColumnsStorage(FEList* list) {
    list->ReleaseColumns();
}

void NFS_THISCALL FEList::ReleaseRowsStorage(FEList* list) {
    list->ReleaseRows();
}

void NFS_THISCALL FEList::ReleaseCellsStorage(FEList* list) {
    list->ReleaseCells();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005be270, nfs::frontend::FEList::SetSizeStorage);
NFS_DIAGNOSTIC_CODE(0x005be270, nfs::frontend::FEList::SetSizeStorage);
NFS_BIND_CODE(0x005ba5d0, nfs::frontend::FEList::ResizeColumnsStorage);
NFS_DIAGNOSTIC_CODE(0x005ba5d0, nfs::frontend::FEList::ResizeColumnsStorage);
NFS_BIND_CODE(0x005ba7e0, nfs::frontend::FEList::ResizeRowsStorage);
NFS_DIAGNOSTIC_CODE(0x005ba7e0, nfs::frontend::FEList::ResizeRowsStorage);
NFS_BIND_CODE(0x005b5ec0, nfs::frontend::FEList::ReleaseGridStorage);
NFS_DIAGNOSTIC_CODE(0x005b5ec0, nfs::frontend::FEList::ReleaseGridStorage);
NFS_BIND_CODE(0x005af8e0, nfs::frontend::FEList::ReleaseColumnsStorage);
NFS_DIAGNOSTIC_CODE(0x005af8e0, nfs::frontend::FEList::ReleaseColumnsStorage);
NFS_BIND_CODE(0x005af910, nfs::frontend::FEList::ReleaseRowsStorage);
NFS_DIAGNOSTIC_CODE(0x005af910, nfs::frontend::FEList::ReleaseRowsStorage);
NFS_BIND_CODE(0x005af940, nfs::frontend::FEList::ReleaseCellsStorage);
NFS_DIAGNOSTIC_CODE(0x005af940, nfs::frontend::FEList::ReleaseCellsStorage);
