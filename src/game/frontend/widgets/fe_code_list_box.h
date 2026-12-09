#pragma once

#include "game/frontend/widgets/feobject.h"
#include "core/original.h"

namespace nfs::frontend {

struct __attribute__((may_alias)) FECodeListBox {
    struct __attribute__((may_alias)) Cell {
        unsigned unk_0;
        unsigned unk_4;
        unsigned unk_8;
        unsigned unk_c;
        unsigned unk_10;
        unsigned unk_14;
        unsigned kind;
        unsigned unk_1c;
        unsigned word_20;
        unsigned word_24;
        unsigned word_28;
        unsigned word_2c;
    };

    FEObject object;
    union {
        unsigned field_5c;
        void* sink;
    };
    union {
        int field_60;
        int columns;
    };
    union {
        int field_64;
        int rows;
    };
    unsigned field_68;
    union {
        unsigned field_6c;
        int logicalColumns;
    };
    union {
        unsigned field_70;
        int logicalRows;
    };
    union {
        int field_74;
        int firstColumn;
    };
    union {
        unsigned field_78;
        int firstRow;
    };
    union {
        unsigned char* field_7c;
        int selectedColumn;
    };
    union {
        unsigned field_80;
        int selectedRow;
    };
    unsigned field_84;
    unsigned field_88;
    union {
        unsigned char* field_8c;
        Cell* cells;
    };
    union {
        unsigned field_90;
        unsigned textSlotCount;
    };
    union {
        unsigned field_94;
        unsigned textWidth;
    };
    union {
        unsigned field_98;
        unsigned usedTextSlots;
    };
    unsigned short** textSlots;
    unsigned short* textStorage;
    unsigned field_a4;
    unsigned field_a8;
    unsigned field_ac;
    unsigned field_b0;
    unsigned field_b4;
    unsigned field_b8;
    unsigned field_bc;
    unsigned field_c0;
    unsigned field_c4;

    __attribute__((force_align_arg_pointer))
    void Initialize();
    __attribute__((force_align_arg_pointer))
    void CopyInitialize(const FECodeListBox* source, unsigned fieldwise);
    __attribute__((force_align_arg_pointer))
    void CopyProperties(const FECodeListBox* source);
    __attribute__((force_align_arg_pointer))
    FECodeListBox* Clone(unsigned fieldwise);
    __attribute__((force_align_arg_pointer))
    void Destroy();
    __attribute__((force_align_arg_pointer))
    FECodeListBox* Delete(unsigned flags);

    static FECodeListBox* NFS_THISCALL InitializeStorage(FECodeListBox* box)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL CopyPropertiesStorage(FECodeListBox* box, const FECodeListBox* source)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static FECodeListBox* NFS_THISCALL CopyInitializeStorage(FECodeListBox* box, const FECodeListBox* source, unsigned fieldwise)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static FECodeListBox* NFS_THISCALL CloneStorage(FECodeListBox* box, unsigned fieldwise)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static void NFS_THISCALL DestroyStorage(FECodeListBox* box)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static FECodeListBox* NFS_THISCALL DeleteStorage(FECodeListBox* box, unsigned flags)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));

    void SetFlags(unsigned bits, bool enabled);
    static unsigned* NFS_THISCALL SelectionColorWords(FECodeListBox*);
    static void* NFS_THISCALL ReadSink(const FECodeListBox*);
    Cell* RawCell(unsigned column, unsigned row);
    Cell* MappedCell(unsigned column, unsigned row);
    bool SampleCell(int column, int row, float* bounds, Cell* record);
    bool MatchesSelection(int column, int row) const;
    void AdvancePulse(unsigned stepWord);
    unsigned short* TakeTextSlot();
    void ReturnTextSlot(unsigned short* slot);
    static int MapAxis(int value, int span, int offset, int modulus);
    int MapColumn(int column) const;
    int MapRow(int row) const;
    int StepAndFlag(int step, int value, int modulus, unsigned sign,
                    unsigned always);
    int ClampSelection(unsigned index, unsigned count, unsigned span) const;
    void SetCellState(Cell* cell, int state);
    void SetAllCellStatesAndWords(int state, unsigned first, unsigned second,
                                 unsigned third);
    void SetAllCellStates(int state);
    void FillCellWord(unsigned value);
    void FillCellPair(const void* pair);
    void FillCellWord1C(unsigned value);
    void SelectRow(unsigned index);

    unsigned Resize(unsigned columnCount, unsigned rowCount);
    void SetTextPool(unsigned slots, unsigned width);
    void SetColumnCount(unsigned count);
    void SetRowCount(unsigned count);
    void SetPosition(int column, int row);
    void SelectColumn(unsigned index);
    void CenterPosition();
    void VisitWindow();
    unsigned char CheckClamp(int base, int far, int near, int upper, int margin);
    bool AdvanceRingCursors(int delta, int* first, int* second, int modulus,
                           unsigned room);
    bool SlideWindow(int delta, int* first, int* second, int modulus,
                     unsigned room, unsigned char sideways);
    void MoveWindow(int columnDelta, int rowDelta);
    void SetRegionWord(unsigned column, unsigned row, unsigned value,
                       unsigned columnCount, unsigned rowCount);
    void SetRegionWord1C(unsigned column, unsigned row, unsigned value,
                         unsigned columnCount, unsigned rowCount);
    void SetRegionPair(unsigned column, unsigned row, const void* pair,
                       unsigned columnCount, unsigned rowCount);
    void SetRegionTriple(unsigned column, unsigned row, unsigned first,
                         unsigned second, unsigned third,
                         unsigned columnCount, unsigned rowCount);
    void SetRegionState(unsigned column, unsigned row, int state,
                        unsigned columnCount, unsigned rowCount);

private:
    using ArgumentWord = unsigned __attribute__((may_alias));
    void CopyPropertiesBorrowed(volatile ArgumentWord* source)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    FECodeListBox* CloneBorrowed(const volatile unsigned* fieldwise)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    FECodeListBox* DeleteBorrowed(const volatile unsigned* flags)
        __attribute__((noipa, force_align_arg_pointer, optimize("no-optimize-sibling-calls")));
    static int SignedRemainder(int value, int divisor);
    static int WrapIndex(int value, int size);
    int WrapCellAxis(int value, bool row) const;
    volatile Cell* CellFor(int column, int row);
    void SlideRowsForward();
    void SlideRowsBackward();
    void SlideColumnsForward();
    void SlideColumnsBackward();
    void Announce(bool callback, int column, int row);
    void Complain(unsigned text);
};

static_assert(sizeof(FECodeListBox::Cell) == 0x30);
static_assert(offsetof(FECodeListBox::Cell, kind) == 0x18);
static_assert(offsetof(FECodeListBox::Cell, word_20) == 0x20);
static_assert(offsetof(FECodeListBox, sink) == 0x5c);
static_assert(offsetof(FECodeListBox, logicalColumns) == 0x6c);
static_assert(offsetof(FECodeListBox, logicalRows) == 0x70);
static_assert(offsetof(FECodeListBox, firstColumn) == 0x74);
static_assert(offsetof(FECodeListBox, firstRow) == 0x78);
static_assert(offsetof(FECodeListBox, selectedColumn) == 0x7c);
static_assert(offsetof(FECodeListBox, selectedRow) == 0x80);
static_assert(sizeof(FECodeListBox) == 0xc8);
static_assert(offsetof(FECodeListBox, object) == 0);
static_assert(offsetof(FECodeListBox, field_5c) == 0x5c);
static_assert(offsetof(FECodeListBox, columns) == 0x60);
static_assert(offsetof(FECodeListBox, rows) == 0x64);
static_assert(offsetof(FECodeListBox, field_68) == 0x68);
static_assert(offsetof(FECodeListBox, field_6c) == 0x6c);
static_assert(offsetof(FECodeListBox, field_70) == 0x70);
static_assert(offsetof(FECodeListBox, field_74) == 0x74);
static_assert(offsetof(FECodeListBox, field_7c) == 0x7c);
static_assert(offsetof(FECodeListBox, field_84) == 0x84);
static_assert(offsetof(FECodeListBox, field_88) == 0x88);
static_assert(offsetof(FECodeListBox, cells) == 0x8c);
static_assert(offsetof(FECodeListBox, textSlotCount) == 0x90);
static_assert(offsetof(FECodeListBox, textWidth) == 0x94);
static_assert(offsetof(FECodeListBox, usedTextSlots) == 0x98);
static_assert(offsetof(FECodeListBox, textSlots) == 0x9c);
static_assert(offsetof(FECodeListBox, textStorage) == 0xa0);
static_assert(offsetof(FECodeListBox, field_a4) == 0xa4);
static_assert(offsetof(FECodeListBox, field_a8) == 0xa8);
static_assert(offsetof(FECodeListBox, field_ac) == 0xac);
static_assert(offsetof(FECodeListBox, field_b0) == 0xb0);
static_assert(offsetof(FECodeListBox, field_b4) == 0xb4);
static_assert(offsetof(FECodeListBox, field_b8) == 0xb8);
static_assert(offsetof(FECodeListBox, field_bc) == 0xbc);
static_assert(offsetof(FECodeListBox, field_c0) == 0xc0);
static_assert(offsetof(FECodeListBox, field_c4) == 0xc4);

}  // namespace nfs::frontend
