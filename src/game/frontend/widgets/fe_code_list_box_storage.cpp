#include "game/memory/runtime_memory.h"
#include "game/frontend/widgets/fe_code_list_box.h"
#include "core/original.h"
#include <bit>

namespace nfs::frontend {
void InitRecords_5af890(void* records, unsigned count);

namespace {
using Cell = FECodeListBox::Cell;

volatile Cell* CellAt(Cell* cells, unsigned index) {
    return reinterpret_cast<volatile Cell*>(
        reinterpret_cast<unsigned>(cells) + index * 0x30u);
}

unsigned short* volatile* SlotAt(unsigned short** slots, unsigned index) {
    return reinterpret_cast<unsigned short* volatile*>(
        reinterpret_cast<unsigned>(slots) + index * 4u);
}

using Word __attribute__((may_alias)) = unsigned;

void CopyForward(void* destination, const void* source, unsigned size) {
    unsigned target = reinterpret_cast<unsigned>(destination);
    unsigned input = reinterpret_cast<unsigned>(source);
    for (unsigned left = size >> 2; left != 0; --left) {
        const unsigned word = *reinterpret_cast<const volatile Word*>(input);
        *reinterpret_cast<volatile Word*>(target) = word;
        input += 4u;
        target += 4u;
    }
    for (unsigned left = size & 3u; left != 0; --left) {
        const unsigned char byte = *reinterpret_cast<const volatile unsigned char*>(input);
        *reinterpret_cast<volatile unsigned char*>(target) = byte;
        ++input;
        ++target;
    }
}

void ZeroBytes(void* destination, unsigned size) {
    unsigned target = reinterpret_cast<unsigned>(destination);
    for (unsigned left = size >> 2; left != 0; --left) {
        *reinterpret_cast<volatile Word*>(target) = 0;
        target += 4u;
    }
    for (unsigned left = size & 3u; left != 0; --left) {
        *reinterpret_cast<volatile unsigned char*>(target) = 0;
        ++target;
    }
}

void ReleaseRun(volatile FECodeListBox* fields, Cell* cells, unsigned count) {
    for (unsigned index = 0; index < count; ++index) {
        volatile Cell* const cell = CellAt(cells, index);
        if (cell->kind == 2u) {
            const unsigned count = fields->usedTextSlots;
            const unsigned held = cell->word_20;
            unsigned short** const slots = fields->textSlots;
            const unsigned slot = count - 1u;
            fields->usedTextSlots = slot;
            *SlotAt(slots, slot) = reinterpret_cast<unsigned short*>(held);
        }
    }
}
}  // namespace

unsigned FECodeListBox::Resize(unsigned columnCount, unsigned rowCount) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    Cell* const oldCells = fields->cells;
    const unsigned oldColumns = static_cast<unsigned>(fields->columns);
    fields->columns = std::bit_cast<int>(columnCount);
    const unsigned oldRows = static_cast<unsigned>(fields->rows);
    fields->rows = std::bit_cast<int>(rowCount);

    const unsigned total = columnCount * rowCount;
    auto* const allocation = static_cast<Cell*>(
        memory::runtime::Allocate(total * 0x30u));
    if (allocation != nullptr && std::bit_cast<int>(total - 1u) >= 0) {
        for (unsigned left = total, index = 0; left != 0; --left, ++index) {
            volatile Cell* const cell = CellAt(allocation, index);
            cell->unk_0 = 0;
            cell->unk_4 = 0x3f800000u;
            cell->unk_8 = 0x3f800000u;
            cell->unk_c = 0;
            cell->unk_10 = 0;
            cell->unk_14 = 0;
            cell->kind = 0;
            cell->word_20 = 0;
            cell->word_24 = 0xffffffffu;
        }
    }

    const unsigned freshColumns = static_cast<unsigned>(fields->columns);
    const unsigned freshRows = static_cast<unsigned>(fields->rows);
    fields->cells = allocation;
    InitRecords_5af890(allocation, freshColumns * freshRows);
    SetColumnCount(static_cast<unsigned>(fields->columns));
    SetRowCount(static_cast<unsigned>(fields->rows));

    if ((*reinterpret_cast<const volatile unsigned char*>(&fields->field_68) & 1u) == 0) {
        const unsigned flags = fields->field_68 | 1u;
        fields->field_68 = flags;
        return flags;
    }

    const unsigned currentColumns = static_cast<unsigned>(fields->columns);
    const unsigned keptColumns = oldColumns > currentColumns ? currentColumns : oldColumns;
    const unsigned currentRows = static_cast<unsigned>(fields->rows);
    const unsigned keptRows = oldRows > currentRows ? currentRows : oldRows;
    if (oldCells == nullptr) {
        const unsigned flags = fields->field_68 | 1u;
        fields->field_68 = flags;
        return flags;
    }

    for (unsigned row = 0; row < keptRows; ++row) {
        const unsigned currentWidth = static_cast<unsigned>(fields->columns);
        const unsigned newBytes = currentWidth * 0x30u;
        Cell* const destination = const_cast<Cell*>(CellAt(fields->cells,
            currentWidth * row));
        const Cell* const source = const_cast<const Cell*>(CellAt(oldCells,
            oldColumns * row));
        // Native copies the new row width, including when it exceeds the old one.
        CopyForward(destination, source, newBytes);
        if (keptColumns < oldColumns) {
            ReleaseRun(fields, const_cast<Cell*>(CellAt(
                oldCells, oldColumns * row + keptColumns)), oldColumns - keptColumns);
        }
    }
    for (unsigned row = keptRows; row < oldRows; ++row) {
        ReleaseRun(fields, const_cast<Cell*>(CellAt(oldCells, oldColumns * row)),
                   oldColumns);
    }
    ::nfs::memory::runtime::Release(oldCells);
    const unsigned flags = fields->field_68 | 1u;
    fields->field_68 = flags;
    return flags;
}

void FECodeListBox::SetTextPool(unsigned slots, unsigned width) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    unsigned short* const oldStorage = fields->textStorage;
    unsigned short** const oldSlots = fields->textSlots;
    fields->textSlotCount = 0;
    fields->usedTextSlots = 0;
    fields->textWidth = 0;
    fields->textStorage = nullptr;
    fields->textSlots = nullptr;

    if (slots != 0 && width != 0) {
        const unsigned bytes = slots * width * 2u;
        fields->textStorage = static_cast<unsigned short*>(
            memory::runtime::Allocate(bytes));
        auto* const newSlots = static_cast<unsigned short**>(
            memory::runtime::Allocate(slots * 4u));
        unsigned short* const newStorage = fields->textStorage;
        fields->textSlots = newSlots;
        ZeroBytes(newStorage, bytes);
        for (unsigned index = 0; index < slots; ++index) {
            unsigned short* const storage = fields->textStorage;
            unsigned short** const table = fields->textSlots;
            *SlotAt(table, index) = reinterpret_cast<unsigned short*>(
                reinterpret_cast<unsigned>(storage) + index * width * 2u);
        }
        fields->textSlotCount = slots;
        fields->textWidth = width;

        if (oldStorage != nullptr && oldSlots != nullptr) {
            for (unsigned row = 0; row < static_cast<unsigned>(fields->rows); ++row) {
                for (unsigned column = 0;
                     column < static_cast<unsigned>(fields->columns); ++column) {
                    const unsigned stride = static_cast<unsigned>(fields->columns);
                    volatile Cell* const cell = CellAt(fields->cells, row * stride + column);
                    if (cell->kind != 2u) {
                        continue;
                    }
                    const unsigned slot = fields->usedTextSlots;
                    unsigned short* place = *SlotAt(fields->textSlots, slot);
                    const auto* from = reinterpret_cast<const volatile unsigned short*>(
                        cell->word_20);
                    fields->usedTextSlots = slot + 1u;
                    *static_cast<volatile unsigned short*>(place) = 0;
                    cell->word_20 = reinterpret_cast<unsigned>(place);
                    if (from == nullptr) {
                        continue;
                    }
                    if (*from != 0) {
                        const unsigned limit = width - 1u;
                        unsigned taken = 0;
                        for (;;) {
                            if (taken == limit) {
                                break;
                            }
                            *static_cast<volatile unsigned short*>(place) = *from;
                            place = reinterpret_cast<unsigned short*>(
                                reinterpret_cast<unsigned>(place) + 2u);
                            from = reinterpret_cast<const volatile unsigned short*>(
                                reinterpret_cast<unsigned>(from) + 2u);
                            ++taken;
                            if (*from == 0) {
                                break;
                            }
                        }
                    }
                    *static_cast<volatile unsigned short*>(place) = 0;
                }
            }
        }
    }
    if (oldStorage != nullptr) {
        ::nfs::memory::runtime::Release(oldStorage);
    }
    if (oldSlots != nullptr) {
        ::nfs::memory::runtime::Release(oldSlots);
    }
}
}  // namespace nfs::frontend
