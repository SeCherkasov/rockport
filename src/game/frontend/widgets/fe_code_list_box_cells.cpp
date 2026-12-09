#include "game/frontend/widgets/fe_code_list_box.h"

namespace nfs::frontend {
namespace {
using Word __attribute__((may_alias)) = unsigned;

unsigned short* volatile* SlotAt(unsigned short** slots, unsigned index) {
    return reinterpret_cast<unsigned short* volatile*>(
        reinterpret_cast<unsigned>(slots) + index * 4u);
}

volatile FECodeListBox::Cell* CellAt(FECodeListBox::Cell* cells, unsigned index) {
    return reinterpret_cast<volatile FECodeListBox::Cell*>(
        reinterpret_cast<unsigned>(cells) + index * 0x30u);
}
}  // namespace

unsigned short* FECodeListBox::TakeTextSlot() {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned count = fields->usedTextSlots;
    unsigned short** const slots = fields->textSlots;
    unsigned short* const slot = *SlotAt(slots, count);
    fields->usedTextSlots = count + 1u;
    *static_cast<volatile unsigned short*>(slot) = 0;
    return slot;
}

void FECodeListBox::ReturnTextSlot(unsigned short* slot) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned count = fields->usedTextSlots - 1u;
    fields->usedTextSlots = count;
    unsigned short** const slots = fields->textSlots;
    *SlotAt(slots, count) = slot;
}

void FECodeListBox::SetCellState(Cell* target, int state) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    auto* const cell = static_cast<volatile Cell*>(target);
    const unsigned previous = cell->kind;
    if (previous == static_cast<unsigned>(state)) {
        return;
    }
    if (previous == 2u) {
        // This inline return captures the table before publishing the count.
        const unsigned count = fields->usedTextSlots;
        const unsigned held = cell->word_20;
        unsigned short** const slots = fields->textSlots;
        const unsigned index = count - 1u;
        fields->usedTextSlots = index;
        *SlotAt(slots, index) = reinterpret_cast<unsigned short*>(held);
        cell->word_20 = 0;
    }
    cell->kind = static_cast<unsigned>(state);
    if (state == 2) {
        cell->word_20 = reinterpret_cast<unsigned>(TakeTextSlot());
    }
}

void FECodeListBox::SetAllCellStatesAndWords(int state, unsigned first,
                                            unsigned second, unsigned third) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    unsigned row = 0;
    if (static_cast<unsigned>(fields->rows) == 0) {
        return;
    }
    do {
        unsigned column = 0;
        if (static_cast<unsigned>(fields->columns) != 0) {
            do {
                Cell* const target = RawCell(column, row);
                SetCellState(target, state);
                auto* const cell = static_cast<volatile Cell*>(target);
                cell->unk_c = first;
                cell->unk_10 = second;
                cell->unk_14 = third;
                ++column;
            } while (column < static_cast<unsigned>(fields->columns));
        }
        ++row;
    } while (row < static_cast<unsigned>(fields->rows));
}

void FECodeListBox::SetAllCellStates(int state) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    unsigned row = 0;
    if (static_cast<unsigned>(fields->rows) == 0) {
        return;
    }
    do {
        unsigned column = 0;
        if (static_cast<unsigned>(fields->columns) != 0) {
            do {
                SetCellState(RawCell(column, row), state);
                ++column;
            } while (column < static_cast<unsigned>(fields->columns));
        }
        ++row;
    } while (row < static_cast<unsigned>(fields->rows));
}

void FECodeListBox::FillCellWord(unsigned value) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    unsigned row = 0;
    if (static_cast<unsigned>(fields->rows) == 0) {
        return;
    }
    unsigned columns = static_cast<unsigned>(fields->columns);
    do {
        unsigned column = 0;
        if (columns != 0) {
            do {
                Cell* const cells = fields->cells;
                CellAt(cells, columns * row + column)->unk_0 = value;
                columns = static_cast<unsigned>(fields->columns);
                ++column;
            } while (column < columns);
        }
        ++row;
    } while (row < static_cast<unsigned>(fields->rows));
}

void FECodeListBox::FillCellPair(const void* pair) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const auto* const words = static_cast<const volatile Word*>(pair);
    unsigned row = 0;
    if (static_cast<unsigned>(fields->rows) == 0) {
        return;
    }
    unsigned columns = static_cast<unsigned>(fields->columns);
    do {
        unsigned column = 0;
        if (columns != 0) {
            do {
                Cell* const cells = fields->cells;
                volatile Cell* const cell = CellAt(cells, columns * row + column);
                cell->unk_4 = words[0];
                cell->unk_8 = words[1];
                columns = static_cast<unsigned>(fields->columns);
                ++column;
            } while (column < columns);
        }
        ++row;
    } while (row < static_cast<unsigned>(fields->rows));
}

void FECodeListBox::FillCellWord1C(unsigned value) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    unsigned row = 0;
    if (static_cast<unsigned>(fields->rows) == 0) {
        return;
    }
    unsigned columns = static_cast<unsigned>(fields->columns);
    do {
        unsigned column = 0;
        if (columns != 0) {
            do {
                Cell* const cells = fields->cells;
                CellAt(cells, columns * row + column)->unk_1c = value;
                columns = static_cast<unsigned>(fields->columns);
                ++column;
            } while (column < columns);
        }
        ++row;
    } while (row < static_cast<unsigned>(fields->rows));
}

}  // namespace nfs::frontend
