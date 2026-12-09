#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/frontend/types/fe_color_channels.h"
#include "game/frontend/widgets/fe_code_list_box.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <bit>

namespace nfs::frontend {

namespace {
using Word __attribute__((may_alias)) = unsigned;

int SignedWord(unsigned value) {
    return std::bit_cast<int>(value);
}

unsigned char FlagsByte(const volatile FECodeListBox* fields) {
    return *reinterpret_cast<const volatile unsigned char*>(&fields->field_68);
}

long double SignedValue(const int& value) {
    long double result;
    asm volatile("fildl %1" : "=t"(result) : "m"(value) : "memory");
    return result;
}

long double CellExtent(const volatile int& count,
                       const volatile unsigned& extent) {
    const int sign = count;
    long double denominator;
    asm volatile("fildl %1" : "=t"(denominator) : "m"(count) : "memory");
    if (sign < 0) {
        const auto* const correction = reinterpret_cast<const volatile unsigned*>(
            NFS_AT(sharedUnsigned32WrapFloat));
        asm volatile("fadds %2" : "=t"(denominator)
                     : "0"(denominator), "m"(*correction) : "memory");
    }
    long double result;
    asm volatile("fdivrs %2" : "=t"(result)
                 : "0"(denominator), "m"(extent) : "memory");
    return result;
}

void StoreBound(float& destination, long double value) {
    // Keep the wide operand for the adjacent bound after this float store.
    asm volatile("fsts %0" : "=m"(destination) : "t"(value) : "memory");
}
}  // namespace

void FECodeListBox::SetFlags(unsigned bits, bool enabled) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned mask = bits & ~1u;
    const unsigned flags = fields->field_68;
    fields->field_68 = enabled ? flags | mask : flags & ~mask;
}

unsigned* NFS_THISCALL FECodeListBox::SelectionColorWords(FECodeListBox* box) {
    return &box->field_ac;
}

void* NFS_THISCALL FECodeListBox::ReadSink(const FECodeListBox* box) {
    return static_cast<const volatile FECodeListBox*>(box)->sink;
}

FECodeListBox::Cell* FECodeListBox::RawCell(unsigned column, unsigned row) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned columns = static_cast<unsigned>(fields->columns);
    const unsigned index = columns * row + column;
    Cell* const base = fields->cells;
    return reinterpret_cast<Cell*>(reinterpret_cast<unsigned>(base) + index * 0x30u);
}

FECodeListBox::Cell* FECodeListBox::MappedCell(unsigned column, unsigned row) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const int mappedRow = MapRow(SignedWord(row));
    const unsigned columns = static_cast<unsigned>(fields->columns);
    const unsigned rowOffset = static_cast<unsigned>(mappedRow) * columns;
    const int mappedColumn = MapColumn(SignedWord(column));
    Cell* const base = fields->cells;
    const unsigned index = rowOffset + static_cast<unsigned>(mappedColumn);
    return reinterpret_cast<Cell*>(reinterpret_cast<unsigned>(base) + index * 0x30u);
}

bool FECodeListBox::MatchesSelection(int column, int row) const {
    const auto* const fields = static_cast<const volatile FECodeListBox*>(this);
    const int foldedColumn = WrapIndex(column, fields->logicalColumns);
    const int foldedRow = WrapIndex(row, fields->logicalRows);
    if (foldedColumn != fields->selectedColumn) {
        return false;
    }
    return foldedRow == fields->selectedRow;
}

int FECodeListBox::MapAxis(int value, int span, int offset, int modulus) {
    if (span == 0) {
        return -1;
    }
    int folded = value;
    if (folded >= span) {
        folded = SignedRemainder(folded, span);
    }
    folded = SignedWord(static_cast<unsigned>(folded) - static_cast<unsigned>(offset));
    if (folded < 0) {
        folded = SignedWord(static_cast<unsigned>(folded) + static_cast<unsigned>(span));
        if (folded < 0) {
            if (modulus <= 1) {
                return 0;
            }
            const int magnitude = SignedWord(0u - static_cast<unsigned>(folded));
            return SignedWord(static_cast<unsigned>(modulus) -
                              static_cast<unsigned>(SignedRemainder(magnitude, modulus)));
        }
    }
    return SignedRemainder(folded, modulus);
}

int FECodeListBox::MapColumn(int column) const {
    return WrapCellAxis(column, false);
}

int FECodeListBox::MapRow(int row) const {
    return WrapCellAxis(row, true);
}

int FECodeListBox::StepAndFlag(int step, int value, int modulus,
                              unsigned sign, unsigned always) {
    if (step == 0) {
        return value;
    }
    const int sum = SignedWord(static_cast<unsigned>(value) + static_cast<unsigned>(step));
    const int folded = WrapIndex(sum, modulus);
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned flags = fields->field_68;
    const unsigned first = step > 0 ? flags | sign : flags & ~sign;
    fields->field_68 = first;
    fields->field_68 = first | always;
    return folded;
}

int FECodeListBox::ClampSelection(unsigned index, unsigned count,
                                unsigned span) const {
    unsigned clamped = index;
    if (clamped >= count) {
        clamped = count != 0 ? count - 1u : 0u;
    }
    const auto* const fields = static_cast<const volatile FECodeListBox*>(this);
    if ((FlagsByte(fields) & 8u) == 0) {
        return SignedWord(clamped);
    }
    return WrapIndex(SignedWord(clamped - (span >> 1)), SignedWord(count));
}

void FECodeListBox::SelectRow(unsigned index) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const unsigned count = static_cast<unsigned>(fields->logicalRows);
    fields->selectedRow = SignedWord(index);
    if (index >= count) {
        index = count != 0 ? count - 1u : 0u;
    }
    int row = SignedWord(index);
    if ((FlagsByte(fields) & 8u) != 0) {
        const unsigned half = static_cast<unsigned>(fields->rows) >> 1;
        row = WrapIndex(SignedWord(index - half), SignedWord(count));
    }
    fields->firstRow = row;
    VisitWindow();
}

bool FECodeListBox::SampleCell(int column, int row, float* bounds, Cell* record) {
    const int mappedColumn = MapColumn(column);
    if (mappedColumn == -1) {
        return false;
    }
    const int mappedRow = MapRow(row);
    if (mappedRow == -1) {
        return false;
    }
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    const long double width = CellExtent(fields->columns, fields->field_84);
    const long double height = CellExtent(fields->rows, fields->field_88);
    const long double left = SignedValue(mappedColumn) * width;
    StoreBound(bounds[0], left);
    StoreBound(bounds[2], left + width);
    const long double top = SignedValue(mappedRow) * height;
    StoreBound(bounds[1], top);
    StoreBound(bounds[3], top + height);

    const Cell* const source = MappedCell(static_cast<unsigned>(column),
                                        static_cast<unsigned>(row));
    unsigned sourceAddress = reinterpret_cast<unsigned>(source);
    unsigned destinationAddress = reinterpret_cast<unsigned>(record);
    for (unsigned word = 0; word != 12; ++word) {
        const unsigned value = *reinterpret_cast<const volatile Word*>(sourceAddress);
        *reinterpret_cast<volatile Word*>(destinationAddress) = value;
        sourceAddress += 4u;
        destinationAddress += 4u;
    }

    const int columnSpan = fields->logicalColumns;
    const int foldedColumn = WrapIndex(column, columnSpan);
    const int rowSpan = fields->logicalRows;
    const int foldedRow = WrapIndex(row, rowSpan);
    if (columnSpan != fields->columns && foldedColumn != fields->selectedColumn) {
        return true;
    }
    if (rowSpan != fields->rows && foldedRow != fields->selectedRow) {
        return true;
    }
    if ((FlagsByte(fields) & 0x14u) == 0) {
        const unsigned color = reinterpret_cast<const FEColorChannels*>(
            SelectionColorWords(this))->PackClamped();
        static_cast<volatile Cell*>(record)->unk_0 = color;
    }
    return true;
}

void FECodeListBox::AdvancePulse(unsigned stepWord) {
    auto* const fields = static_cast<volatile FECodeListBox*>(this);
    using Callback = void(void*);
    auto* const callback = reinterpret_cast<Callback*>(fields->field_bc);
    if (callback != nullptr) {
        callback(this);
    }

    const auto* const zero = reinterpret_cast<const volatile unsigned*>(
        NFS_AT(sharedFloatZero));
    const auto* const one = reinterpret_cast<const volatile unsigned*>(
        NFS_AT(sharedUnitAndBaseInterface));
    long double position;
    unsigned short status;
    // The first store rounds to float; both bounds compare the wide sum.
    asm volatile("flds %[step]; fmuls %[rate]; fadds %[phase]; "
                 "fcoms %[zero]; fsts %[phase]; fnstsw %%ax"
                 : "=t"(position), "=a"(status),
                   [phase] "+m"(fields->field_a4)
                 : [step] "m"(stepWord), [rate] "m"(fields->field_a8),
                   [zero] "m"(*zero)
                 : "memory");
    if ((status & 0x0500u) == 0x0100u) {
        fields->field_a4 = 0;
        asm volatile("flds %0; fchs; fstps %0"
                     : "+m"(fields->field_a8) : : "memory", "st");
        return;
    }
    asm volatile("fcoms %[one]; fnstsw %%ax"
                 : "=a"(status) : "t"(position), [one] "m"(*one) : "memory");
    if ((status & 0x4100u) == 0) {
        asm volatile("flds %[rate]; movl $0x3f800000, %[phase]; "
                     "fchs; fstps %[rate]"
                     : [rate] "+m"(fields->field_a8),
                       [phase] "=m"(fields->field_a4)
                     : : "memory", "st");
    }
}

}  // namespace nfs::frontend
