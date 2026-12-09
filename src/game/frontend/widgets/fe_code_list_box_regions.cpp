#include "game/frontend/widgets/fe_code_list_box.h"
#include <bit>

namespace nfs::frontend {
namespace {
int Add(int first, int second) {
    return std::bit_cast<int>(static_cast<unsigned>(first) + static_cast<unsigned>(second));
}

int Subtract(int first, int second) {
    return std::bit_cast<int>(static_cast<unsigned>(first) - static_cast<unsigned>(second));
}

unsigned short* volatile* SlotAt(unsigned short** slots, unsigned index) {
    return reinterpret_cast<unsigned short* volatile*>(
        reinterpret_cast<unsigned>(slots) + index * 4u);
}
}  // namespace

int FECodeListBox::WrapCellAxis(int value, bool row) const {
    auto* const fields = static_cast<const volatile FECodeListBox*>(this);
    const int span = row ? fields->logicalRows : fields->logicalColumns;
    const int count = row ? fields->rows : fields->columns;
    if (span == 0) {
        return -1;
    }
    int folded = value;
    if (folded >= span) {
        folded = SignedRemainder(folded, span);
    }
    folded = Subtract(folded, row ? fields->firstRow : fields->firstColumn);
    if (folded < 0) {
        folded = Add(folded, span);
        if (folded < 0) {
            if (count <= 1) {
                return 0;
            }
            return Subtract(count, SignedRemainder(Subtract(0, folded), count));
        }
    }
    return SignedRemainder(folded, count);
}

volatile FECodeListBox::Cell* FECodeListBox::CellFor(int column, int row) {
    const int x = WrapCellAxis(column, false);
    const int y = WrapCellAxis(row, true);
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned index = static_cast<unsigned>(fields->columns)
        * static_cast<unsigned>(y) + static_cast<unsigned>(x);
    return reinterpret_cast<volatile Cell*>(
        reinterpret_cast<unsigned>(fields->cells) + index * 0x30u);
}

void FECodeListBox::SetRegionWord(unsigned column, unsigned row, unsigned value,
                                 unsigned columnCount, unsigned rowCount) {
    const unsigned lastColumn = column + columnCount;
    const unsigned lastRow = row + rowCount;
    for (unsigned y = row; y < lastRow; ++y) {
        for (unsigned x = column; x < lastColumn; ++x) {
            CellFor(std::bit_cast<int>(x), std::bit_cast<int>(y))->unk_0 = value;
        }
    }
}

void FECodeListBox::SetRegionWord1C(unsigned column, unsigned row, unsigned value,
                                   unsigned columnCount, unsigned rowCount) {
    const unsigned lastColumn = column + columnCount;
    const unsigned lastRow = row + rowCount;
    for (unsigned y = row; y < lastRow; ++y) {
        for (unsigned x = column; x < lastColumn; ++x) {
            CellFor(std::bit_cast<int>(x), std::bit_cast<int>(y))->unk_1c = value;
        }
    }
}

void FECodeListBox::SetRegionPair(unsigned column, unsigned row, const void* pair,
                                 unsigned columnCount, unsigned rowCount) {
    const unsigned lastColumn = column + columnCount;
    const unsigned lastRow = row + rowCount;
    for (unsigned y = row; y < lastRow; ++y) {
        for (unsigned x = column; x < lastColumn; ++x) {
            volatile Cell* const cell = CellFor(std::bit_cast<int>(x), std::bit_cast<int>(y));
            cell->unk_4 = *static_cast<const volatile unsigned*>(pair);
            cell->unk_8 = *reinterpret_cast<const volatile unsigned*>(
                reinterpret_cast<unsigned>(pair) + 4u);
        }
    }
}

void FECodeListBox::SetRegionTriple(unsigned column, unsigned row, unsigned first,
                                   unsigned second, unsigned third,
                                   unsigned columnCount, unsigned rowCount) {
    const unsigned lastColumn = column + columnCount;
    const unsigned lastRow = row + rowCount;
    for (unsigned y = row; y < lastRow; ++y) {
        for (unsigned x = column; x < lastColumn; ++x) {
            volatile Cell* const cell = CellFor(std::bit_cast<int>(x), std::bit_cast<int>(y));
            cell->unk_c = first;
            cell->unk_10 = second;
            cell->unk_14 = third;
        }
    }
}

void FECodeListBox::SetRegionState(unsigned column, unsigned row, int state,
                                  unsigned columnCount, unsigned rowCount) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned lastColumn = column + columnCount;
    const unsigned lastRow = row + rowCount;
    for (unsigned y = row; y < lastRow; ++y) {
        for (unsigned x = column; x < lastColumn; ++x) {
            volatile Cell* const cell = CellFor(std::bit_cast<int>(x), std::bit_cast<int>(y));
            const unsigned previous = cell->kind;
            if (previous == static_cast<unsigned>(state)) {
                continue;
            }
            if (previous == 2u) {
                const unsigned count = fields->usedTextSlots;
                const unsigned held = cell->word_20;
                unsigned short** const slots = fields->textSlots;
                const unsigned top = count - 1u;
                fields->usedTextSlots = top;
                *SlotAt(slots, top) = reinterpret_cast<unsigned short*>(held);
                cell->word_20 = 0;
            }
            cell->kind = static_cast<unsigned>(state);
            if (state == 2) {
                const unsigned top = fields->usedTextSlots;
                unsigned short* const spare = *SlotAt(fields->textSlots, top);
                fields->usedTextSlots = top + 1u;
                *static_cast<volatile unsigned short*>(spare) = 0;
                cell->word_20 = reinterpret_cast<unsigned>(spare);
            }
        }
    }
}
}  // namespace nfs::frontend
