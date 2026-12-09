#include "game/frontend/widgets/fe_code_list_box.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/string/string.h"
#include "game/frontend/original_data/objects.h"
#include <bit>

namespace nfs::frontend {
int PositiveMod(int value, int modulus);

namespace {
int Add(int first, int second) {
    return std::bit_cast<int>(static_cast<unsigned>(first) + static_cast<unsigned>(second));
}

int Subtract(int first, int second) {
    return std::bit_cast<int>(static_cast<unsigned>(first) - static_cast<unsigned>(second));
}

using Cell = FECodeListBox::Cell;
volatile Cell* CellAt(volatile FECodeListBox* fields, unsigned index) {
    return reinterpret_cast<volatile Cell*>(
        reinterpret_cast<unsigned>(fields->cells) + index * 0x30u);
}

void MoveCell(volatile Cell* destination, const volatile Cell* source) {
    CopyWords(const_cast<Cell*>(destination), const_cast<const Cell*>(source), 0xcu);
}

using Visit = void(unsigned context, void* owner, int column, int row);
using SinkVisit = void NFS_THISCALL(void* sink, void* owner, int column, int row);
using Report = void NFS_THISCALL(void* sink, unsigned key, void* owner,
                                 int level, int flag);

SinkVisit* SinkSlot(void* table) {
    return *reinterpret_cast<SinkVisit* volatile*>(
        reinterpret_cast<unsigned>(table) + 0x4cu);
}

template <class Fn>
Fn* VirtualAt(void* object, unsigned offset) {
    auto* const table = *static_cast<unsigned char* volatile*>(object);
    return *reinterpret_cast<Fn* volatile*>(table + offset);
}
}  // namespace

int FECodeListBox::SignedRemainder(int value, int divisor) {
    int remainder;
    // Keep native CDQ/IDIV faults, including zero and INT_MIN / -1.
    __asm__ volatile("cdq; idivl %[divisor]"
                     : "+a"(value), "=&d"(remainder)
                     : [divisor] "r"(divisor)
                     : "memory", "cc");
    return remainder;
}

int FECodeListBox::WrapIndex(int value, int size) {
    if (value >= 0) {
        return SignedRemainder(value, size);
    }
    if (size > 1) {
        return Subtract(size, SignedRemainder(Subtract(0, value), size));
    }
    return 0;
}

void FECodeListBox::SetColumnCount(unsigned count) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned selected = static_cast<unsigned>(fields->selectedColumn);
    fields->logicalColumns = std::bit_cast<int>(count);
    int value = std::bit_cast<int>(selected < count ? selected : count == 0 ? 0u : count - 1u);
    if ((*reinterpret_cast<const volatile unsigned char*>(&fields->field_68) & 8u) != 0) {
        value = Subtract(value,
            std::bit_cast<int>(static_cast<unsigned>(fields->columns) >> 1));
        value = WrapIndex(value, std::bit_cast<int>(count));
    }
    fields->firstColumn = value;
}

void FECodeListBox::SetRowCount(unsigned count) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned selected = static_cast<unsigned>(fields->selectedRow);
    fields->logicalRows = std::bit_cast<int>(count);
    int value = std::bit_cast<int>(selected < count ? selected : count == 0 ? 0u : count - 1u);
    if ((*reinterpret_cast<const volatile unsigned char*>(&fields->field_68) & 8u) != 0) {
        value = Subtract(value, std::bit_cast<int>(static_cast<unsigned>(fields->rows) >> 1));
        value = WrapIndex(value, std::bit_cast<int>(count));
    }
    fields->firstRow = value;
}

void FECodeListBox::SetPosition(int column, int row) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const int columnCount = fields->logicalColumns;
    fields->selectedColumn = column;
    fields->selectedRow = row;
    int placed = static_cast<unsigned>(column) < static_cast<unsigned>(columnCount)
        ? column : columnCount != 0 ? Subtract(columnCount, 1) : 0;
    const bool ring = (fields->field_68 & 8u) != 0;
    if (ring) {
        placed = WrapIndex(Subtract(placed,
            std::bit_cast<int>(static_cast<unsigned>(fields->columns) >> 1)), columnCount);
    }
    const int rowCount = fields->logicalRows;
    fields->firstColumn = placed;
    placed = static_cast<unsigned>(row) < static_cast<unsigned>(rowCount)
        ? row : rowCount != 0 ? Subtract(rowCount, 1) : 0;
    if (ring) {
        placed = WrapIndex(Subtract(placed,
            std::bit_cast<int>(static_cast<unsigned>(fields->rows) >> 1)), rowCount);
    }
    fields->firstRow = placed;
    VisitWindow();
}

void FECodeListBox::SelectColumn(unsigned index) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned count = static_cast<unsigned>(fields->logicalColumns);
    fields->selectedColumn = std::bit_cast<int>(index);
    const unsigned chosen = index < count ? index : count != 0 ? count - 1u : 0u;
    int placed = std::bit_cast<int>(chosen);
    if ((*reinterpret_cast<const volatile unsigned char*>(&fields->field_68) & 8u) != 0) {
        placed = WrapIndex(std::bit_cast<int>(chosen -
            (static_cast<unsigned>(fields->columns) >> 1)), std::bit_cast<int>(count));
    }
    fields->firstColumn = placed;
    VisitWindow();
}

void FECodeListBox::CenterPosition() {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    if ((*reinterpret_cast<const volatile unsigned char*>(&fields->field_68) & 8u) != 0) {
        const int row = std::bit_cast<int>(static_cast<unsigned>(fields->rows) >> 1);
        const int column = std::bit_cast<int>(static_cast<unsigned>(fields->columns) >> 1);
        SetPosition(column, row);
        return;
    }
    SetPosition(0, 0);
}

void FECodeListBox::Announce(bool callback, int column, int row) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    if (callback) {
        const unsigned context = fields->field_c4;
        auto* const visit = reinterpret_cast<Visit*>(fields->field_c0);
        visit(context, this, column, row);
    } else {
        void* const target = fields->sink;
        VirtualAt<SinkVisit>(target, 0x4c)(target, this, column, row);
    }
}

void FECodeListBox::VisitWindow() {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned width = static_cast<unsigned>(fields->logicalColumns);
    if (width == 0) {
        return;
    }
    const unsigned height = static_cast<unsigned>(fields->logicalRows);
    if (height == 0) {
        return;
    }
    const unsigned visibleRows = static_cast<unsigned>(fields->rows);
    if (visibleRows == 0) {
        return;
    }
    const unsigned visibleColumns = static_cast<unsigned>(fields->columns);
    if (visibleColumns == 0) {
        return;
    }
    int row = fields->firstRow;
    const int first = fields->firstColumn;
    const unsigned rowCount = visibleRows > height ? height : visibleRows;
    const unsigned columnCount = visibleColumns > width ? width : visibleColumns;
    const bool callback = fields->field_c0 != 0;
    if (!callback && fields->sink == nullptr) {
        return;
    }
    for (unsigned left = rowCount; left != 0; --left) {
        int column = first;
        for (unsigned across = columnCount; across != 0; --across) {
            Announce(callback, column, row);
            column = WrapIndex(Add(column, 1), fields->logicalColumns);
        }
        row = WrapIndex(Add(row, 1), fields->logicalRows);
    }
}

void FECodeListBox::Complain(unsigned text) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    void* const target = fields->sink;
    const unsigned key = str::HashUpperUnsigned(reinterpret_cast<const char*>(text));
    VirtualAt<Report>(target, 0x18)(target, key, this, 0xff, 0);
}

unsigned char FECodeListBox::CheckClamp(int base, int far, int near,
                                       int upper, int margin) {
    const unsigned flags = static_cast<volatile FECodeListBox*>(this)->field_68;
    if ((flags & 4u) != 0 && upper <= margin) {
        Complain(NFS_AT(rdata_008A2D0C));
        Complain(NFS_AT(rdata_008A2D00));
        return 0;
    }
    if ((flags & 2u) == 0) {
        return 1;
    }
    const int total = Add((flags & 4u) != 0 ? far : near, base);
    const int limit = (flags & 4u) != 0 ? Subtract(upper, margin) : upper;
    if (total < 0) {
        Complain(NFS_AT(rdata_008A2D0C));
        return 0;
    }
    if (total < limit) {
        return 1;
    }
    Complain(NFS_AT(rdata_008A2D00));
    return 0;
}

bool FECodeListBox::AdvanceRingCursors(int delta, int* first, int* second,
                                      int modulus, unsigned room) {
    const unsigned flags = static_cast<volatile FECodeListBox*>(this)->field_68;
    auto* const firstCursor = static_cast<volatile int*>(first);
    auto* const secondCursor = static_cast<volatile int*>(second);
    if ((flags & 8u) != 0) {
        *firstCursor = WrapIndex(Add(*firstCursor, delta), modulus);
        *secondCursor = WrapIndex(Add(*secondCursor, delta), modulus);
        return true;
    }
    if ((flags & 4u) != 0 && (flags & 2u) != 0) {
        const int placed = WrapIndex(Add(*firstCursor, delta), modulus);
        *firstCursor = placed;
        *secondCursor = placed;
        return true;
    }
    const int stood = *secondCursor;
    const int moved = WrapIndex(Add(stood, delta), modulus);
    *secondCursor = moved;
    if (delta < 0) {
        if (*firstCursor != stood) {
            return false;
        }
        *firstCursor = moved;
        return true;
    }
    const int held = *firstCursor;
    if (held == stood) {
        return false;
    }
    const unsigned between = static_cast<unsigned>(moved) - static_cast<unsigned>(held)
        + (static_cast<unsigned>(held) < static_cast<unsigned>(moved)
            ? 0u : static_cast<unsigned>(modulus));
    if (between < room) {
        return false;
    }
    *firstCursor = PositiveMod(Add(held, delta), modulus);
    return true;
}

void FECodeListBox::SlideRowsForward() {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned across = static_cast<unsigned>(fields->columns);
    const unsigned last = across - 1u;
    const int period = fields->logicalColumns;
    const int origin = fields->firstColumn;
    const int arriving = PositiveMod(
        std::bit_cast<int>(static_cast<unsigned>(origin) + across - 1u), period);
    const bool callback = fields->field_c0 != 0;
    if (!callback && fields->sink == nullptr) {
        return;
    }
    for (unsigned row = 0; row < static_cast<unsigned>(fields->rows); ++row) {
        const unsigned stride = static_cast<unsigned>(fields->columns);
        const unsigned kept = CellAt(fields, stride * row)->word_20;
        unsigned column = 0;
        while (column < last) {
            const unsigned freshStride = static_cast<unsigned>(fields->columns);
            volatile Cell* const cell = CellAt(fields, freshStride * row + column);
            auto* const source = reinterpret_cast<const volatile Cell*>(
                reinterpret_cast<unsigned>(cell) + 0x30u);
            MoveCell(cell, source);
            ++column;
        }
        const unsigned freshStride = static_cast<unsigned>(fields->columns);
        CellAt(fields, freshStride * row + column)->word_20 = kept;
        if (callback) {
            const int value = Add(fields->firstRow, std::bit_cast<int>(row));
            const int size = fields->logicalRows;
            Announce(true, arriving, WrapIndex(value, size));
        } else {
            const int size = fields->logicalRows;
            const int value = fields->firstRow;
            void* const target = fields->sink;
            void* const table = *static_cast<void* volatile*>(target);
            const int arrivedRow = PositiveMod(Add(value, std::bit_cast<int>(row)), size);
            SinkSlot(table)(target, this, arriving, arrivedRow);
        }
    }
}

void FECodeListBox::SlideRowsBackward() {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const bool callback = fields->field_c0 != 0;
    if (!callback && fields->sink == nullptr) {
        return;
    }
    for (unsigned row = 0; row < static_cast<unsigned>(fields->rows); ++row) {
        const unsigned stride = static_cast<unsigned>(fields->columns);
        int column = std::bit_cast<int>(stride - 1u);
        const unsigned kept = CellAt(fields,
            stride * row + static_cast<unsigned>(column))->word_20;
        while (column != 0) {
            const unsigned freshStride = static_cast<unsigned>(fields->columns);
            volatile Cell* const cell = CellAt(fields,
                freshStride * row + static_cast<unsigned>(column));
            auto* const source = reinterpret_cast<const volatile Cell*>(
                reinterpret_cast<unsigned>(cell) - 0x30u);
            MoveCell(cell, source);
            column = Subtract(column, 1);
        }
        const unsigned freshStride = static_cast<unsigned>(fields->columns);
        CellAt(fields, freshStride * row + static_cast<unsigned>(column))->word_20 = kept;
        if (callback) {
            const int value = Add(fields->firstRow, std::bit_cast<int>(row));
            const int size = fields->logicalRows;
            const int arrivedRow = WrapIndex(value, size);
            const unsigned context = fields->field_c4;
            const int arrivedColumn = fields->firstColumn;
            auto* const visit = reinterpret_cast<Visit*>(fields->field_c0);
            visit(context, this, arrivedColumn, arrivedRow);
        } else {
            const int size = fields->logicalRows;
            const int value = fields->firstRow;
            void* const target = fields->sink;
            void* const table = *static_cast<void* volatile*>(target);
            const int arrivedRow = PositiveMod(Add(value, std::bit_cast<int>(row)), size);
            const int arrivedColumn = fields->firstColumn;
            SinkSlot(table)(target, this, arrivedColumn, arrivedRow);
        }
    }
}

void FECodeListBox::SlideColumnsForward() {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned down = static_cast<unsigned>(fields->rows);
    const unsigned last = down - 1u;
    const int period = fields->logicalRows;
    const int origin = fields->firstRow;
    const int arriving = PositiveMod(
        std::bit_cast<int>(static_cast<unsigned>(origin) + down - 1u), period);
    const bool callback = fields->field_c0 != 0;
    if (!callback && fields->sink == nullptr) {
        return;
    }
    for (unsigned column = 0; column < static_cast<unsigned>(fields->columns); ++column) {
        const unsigned kept = CellAt(fields, column)->word_20;
        unsigned row = 0;
        while (row < last) {
            const unsigned stride = static_cast<unsigned>(fields->columns);
            Cell* const base = fields->cells;
            const unsigned index = stride * row + column;
            auto* const destination = reinterpret_cast<volatile Cell*>(
                reinterpret_cast<unsigned>(base) + index * 0x30u);
            auto* const source = reinterpret_cast<const volatile Cell*>(
                reinterpret_cast<unsigned>(base) + (index + stride) * 0x30u);
            MoveCell(destination, source);
            ++row;
        }
        const unsigned stride = static_cast<unsigned>(fields->columns);
        CellAt(fields, stride * row + column)->word_20 = kept;
        if (callback) {
            const int value = Add(fields->firstColumn, std::bit_cast<int>(column));
            const int size = fields->logicalColumns;
            Announce(true, WrapIndex(value, size), arriving);
        } else {
            const int size = fields->logicalColumns;
            const int value = fields->firstColumn;
            void* const target = fields->sink;
            void* const table = *static_cast<void* volatile*>(target);
            const int arrivedColumn = PositiveMod(Add(value, std::bit_cast<int>(column)),
                size);
            SinkSlot(table)(target, this, arrivedColumn, arriving);
        }
    }
}

void FECodeListBox::SlideColumnsBackward() {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const bool callback = fields->field_c0 != 0;
    if (!callback && fields->sink == nullptr) {
        return;
    }
    for (unsigned column = 0; column < static_cast<unsigned>(fields->columns); ++column) {
        const unsigned stride = static_cast<unsigned>(fields->columns);
        int row = std::bit_cast<int>(static_cast<unsigned>(fields->rows) - 1u);
        const unsigned kept = CellAt(fields,
            stride * static_cast<unsigned>(row) + column)->word_20;
        while (row != 0) {
            const unsigned freshStride = static_cast<unsigned>(fields->columns);
            const unsigned index = freshStride * static_cast<unsigned>(row) + column;
            const volatile Cell* const source = CellAt(fields, index - freshStride);
            volatile Cell* const destination = CellAt(fields, index);
            MoveCell(destination, source);
            row = Subtract(row, 1);
        }
        CellAt(fields, column)->word_20 = kept;
        if (callback) {
            const int value = Add(fields->firstRow, row);
            const int size = fields->logicalRows;
            const int arrivedRow = WrapIndex(value, size);
            const unsigned context = fields->field_c4;
            const int arrivedColumn = fields->firstColumn;
            auto* const visit = reinterpret_cast<Visit*>(fields->field_c0);
            visit(context, this, arrivedColumn, arrivedRow);
        } else {
            const int size = fields->logicalRows;
            const int value = fields->firstRow;
            void* const target = fields->sink;
            void* const table = *static_cast<void* volatile*>(target);
            const int arrivedRow = PositiveMod(Add(value, row), size);
            const int arrivedColumn = fields->firstColumn;
            SinkSlot(table)(target, this, arrivedColumn, arrivedRow);
        }
    }
}

bool FECodeListBox::SlideWindow(int delta, int* first, int* second, int modulus,
                                unsigned room, unsigned char sideways) {
    if (delta == 0) {
        return false;
    }
    const int near = *static_cast<volatile int*>(second);
    const int far = *static_cast<volatile int*>(first);
    if (CheckClamp(delta, far, near, modulus, std::bit_cast<int>(room)) == 0) {
        return false;
    }
    if (!AdvanceRingCursors(delta, first, second, modulus, room)) {
        return false;
    }
    if (modulus == 0) {
        return true;
    }
    if (sideways != 0) {
        if (delta > 0) {
            SlideRowsForward();
        } else {
            SlideRowsBackward();
        }
    } else if (delta > 0) {
        SlideColumnsForward();
    } else {
        SlideColumnsBackward();
    }
    return true;
}

void FECodeListBox::MoveWindow(int columnDelta, int rowDelta) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned columnRoom = static_cast<unsigned>(fields->columns);
    const int columnModulus = fields->logicalColumns;
    SlideWindow(columnDelta, &firstColumn, &selectedColumn, columnModulus,
                columnRoom, 1);
    const unsigned rowRoom = static_cast<unsigned>(fields->rows);
    const int rowModulus = fields->logicalRows;
    SlideWindow(rowDelta, &firstRow, &selectedRow, rowModulus, rowRoom, 0);
}
}  // namespace nfs::frontend
