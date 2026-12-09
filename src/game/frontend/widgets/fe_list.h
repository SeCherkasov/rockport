#pragma once

#include "game/frontend/widgets/feobject.h"
#include "core/original.h"

namespace nfs::frontend {

// List (kind 4), with independent axis arrays and 0x30-byte cells.
struct __attribute__((may_alias)) FEList {
    struct __attribute__((may_alias)) AxisEntry {
        unsigned sizeWord;
        unsigned positionWord;
        unsigned flags;
    };

    struct __attribute__((may_alias)) Cell {
        unsigned packedWord;
        unsigned word4;
        unsigned word8;
        unsigned unk_c;
        unsigned unk_10;
        unsigned unk_14;
        unsigned kind;
        unsigned unk_1c;
        union {
            void* payload;
            unsigned short* text;
            unsigned payloadWord;
        };
        unsigned unk_24;
        unsigned unk_28;
        unsigned unk_2c;
    };

    FEObject object;
    unsigned flags;
    unsigned columnCount;
    unsigned rowCount;
    unsigned viewportWidthWord;
    unsigned viewportHeightWord;
    unsigned scrollXWord;
    unsigned scrollYWord;
    AxisEntry* columns;
    AxisEntry* rows;
    unsigned scaleXWord;
    unsigned scaleYWord;
    unsigned currentColumn;
    unsigned currentRow;
    Cell* cells;
    unsigned unk_94;
    unsigned unk_98;
    unsigned unk_9c;
    unsigned unk_a0;
    unsigned unk_a4;
    unsigned unk_a8;

    void Initialize();
    void CopyInitialize(const FEList* source);
    __attribute__((noipa)) void Destroy();
    FEList* Delete(unsigned flags);

    static FEList* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        InitializeStorage(FEList* list);
    static FEList* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        CopyInitializeStorage(FEList* list, const FEList* source);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DestroyStorage(FEList* list);
    static FEList* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        DeleteStorage(FEList* list, unsigned flags);

    // Native grid, axis, and cell boundaries. Ordinary calls use the methods below.
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetSizeStorage(FEList* list, unsigned columns, unsigned rows);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ResizeColumnsStorage(FEList* list, unsigned count);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ResizeRowsStorage(FEList* list, unsigned count);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ReleaseGridStorage(FEList* list);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ReleaseColumnsStorage(FEList* list);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ReleaseRowsStorage(FEList* list);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        ReleaseCellsStorage(FEList* list);
    static Cell* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        CurrentCellStorage(FEList* list);
    static AxisEntry* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        CurrentColumnStorage(FEList* list);
    static AxisEntry* NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        CurrentRowStorage(FEList* list);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetCurrentColumnStorage(FEList* list, unsigned index);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetCurrentRowStorage(FEList* list, unsigned index);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetColumnSizeStorage(FEList* list, float size);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetRowSizeStorage(FEList* list, float size);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        StepRowFirstStorage(FEList* list);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        StepColumnFirstStorage(FEList* list);
    static int NFS_THISCALL
        __attribute__((naked))
        LocateColumnStorage(FEList* list);
    static int NFS_THISCALL
        __attribute__((naked))
        LocateRowStorage(FEList* list);
    static unsigned NFS_THISCALL
        __attribute__((naked))
        FitColumnsStorage(FEList* list);
    static unsigned NFS_THISCALL
        __attribute__((naked))
        FitRowsStorage(FEList* list);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        RebuildAxesStorage(FEList* list);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetFlag4Storage(FEList* list, unsigned packet);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetCellKindStorage(FEList* list, unsigned kind);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetCellTextStorage(FEList* list, const unsigned short* text);
    static bool NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        MeasureCellStorage(FEList* list, int column, int row, float* box,
                           float* clipped, void* cell, unsigned* flags);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetCellPackedWordStorage(FEList* list, const void* source);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetCellPairStorage(FEList* list, const unsigned* source);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetCellTripleStorage(FEList* list, unsigned first, unsigned second,
                             unsigned third);
    static void NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        SetCellQuadStorage(FEList* list, const unsigned* source);

    void SetSize(unsigned columns, unsigned rows);
    void ResizeColumns(unsigned count);
    void ResizeRows(unsigned count);
    __attribute__((noipa)) void ReleaseGrid();
    void ReleaseColumns();
    void ReleaseRows();
    __attribute__((noipa)) void ReleaseCells();

    Cell* CurrentCell();
    AxisEntry* CurrentColumn();
    AxisEntry* CurrentRow();
    void SetCurrentColumn(unsigned index);
    void SetCurrentRow(unsigned index);
    void SetColumnSize(unsigned sizeWord);
    void SetRowSize(unsigned sizeWord);
    void StepRowFirst();
    void StepColumnFirst();
    int LocateColumn();
    int LocateRow();
    unsigned FitColumns();
    unsigned FitRows();
    void RebuildAxes();
    // The physical bool clears bit 4 when true, and sets it when false.
    void SetFlag4(bool clear);

    void SetCellKind(unsigned kind);
    void SetCellText(const unsigned short* text);
    bool MeasureCell(int column, int row, float* box, float* clipped,
                     void* cell, unsigned* flags);
    void SetCellPackedWord(const void* source);
    void SetCellPair(const unsigned* source);
    void SetCellTriple(unsigned first, unsigned second, unsigned third);
    void SetCellQuad(const unsigned* source);

private:
    __attribute__((noipa)) void SetCurrentColumnBorrowed(
        const volatile unsigned& index);
    __attribute__((noipa)) void SetCurrentRowBorrowed(
        const volatile unsigned& index);
    __attribute__((noipa)) void SetCellKindBorrowed(
        const volatile unsigned& kind);
    __attribute__((noipa)) void SetCellPairBorrowed(
        const unsigned* const volatile& source);
    __attribute__((noipa)) void SetCellQuadBorrowed(
        const unsigned* const volatile& source);
    __attribute__((noipa)) void SetSizeBorrowed(
        volatile unsigned& columns, const volatile unsigned& rows);
    __attribute__((noipa)) void ResizeColumnsBorrowed(
        const volatile unsigned& count);
    __attribute__((noipa)) void ResizeRowsBorrowed(
        const volatile unsigned& count);
    __attribute__((noipa)) void SetColumnSizeBorrowed(
        const volatile unsigned& sizeWord);
    __attribute__((noipa)) void SetRowSizeBorrowed(
        const volatile unsigned& sizeWord);
    __attribute__((noipa)) void SetCellTextBorrowed(
        const unsigned short* const volatile& text);
    __attribute__((noipa)) void SetCellTripleBorrowed(
        const volatile unsigned& first, const volatile unsigned& second,
        const volatile unsigned& third);
    __attribute__((noipa)) bool MeasureCellBorrowed(
        const volatile int& column, const volatile int& row,
        float* volatile& box, float* const volatile& clipped,
        void* const volatile& cell, unsigned* const volatile& flags);
    static int NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        LocateColumnPreservingBody(FEList* list);
    static int NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        LocateRowPreservingBody(FEList* list);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        FitColumnsPreservingBody(FEList* list);
    static unsigned NFS_THISCALL
        __attribute__((noipa, force_align_arg_pointer,
                       optimize("no-optimize-sibling-calls")))
        FitRowsPreservingBody(FEList* list);
    __attribute__((noipa)) void CopyInitializeBorrowed(
        const FEList* const& sourceArgument);
    __attribute__((noipa)) FEList* DeleteBorrowed(
        const volatile unsigned char* flags);
    struct CopyContext;
    struct StorageContext;
    static void CopyBody(void* payload);
    static void UnwindCopy(void* payload);
    static void SetSizeBody(void* payload);
    static void ResizeColumnsBody(void* payload);
    static void ResizeRowsBody(void* payload);
    static void UnwindStorage(void* payload);
    static void CopyBytes(void* destination, const void* source, unsigned bytes);
    static void ZeroBytes(void* destination, unsigned bytes);
};

static_assert(sizeof(FEList::AxisEntry) == 0xc);
static_assert(offsetof(FEList::AxisEntry, positionWord) == 4);
static_assert(offsetof(FEList::AxisEntry, flags) == 8);
static_assert(sizeof(FEList::Cell) == 0x30);
static_assert(offsetof(FEList::Cell, kind) == 0x18);
static_assert(offsetof(FEList::Cell, payload) == 0x20);
static_assert(offsetof(FEList::Cell, unk_2c) == 0x2c);
static_assert(sizeof(FEList) == 0xac);
static_assert(offsetof(FEList, object) == 0);
static_assert(offsetof(FEList, flags) == 0x5c);
static_assert(offsetof(FEList, columnCount) == 0x60);
static_assert(offsetof(FEList, rowCount) == 0x64);
static_assert(offsetof(FEList, viewportWidthWord) == 0x68);
static_assert(offsetof(FEList, viewportHeightWord) == 0x6c);
static_assert(offsetof(FEList, scrollXWord) == 0x70);
static_assert(offsetof(FEList, scrollYWord) == 0x74);
static_assert(offsetof(FEList, columns) == 0x78);
static_assert(offsetof(FEList, rows) == 0x7c);
static_assert(offsetof(FEList, scaleXWord) == 0x80);
static_assert(offsetof(FEList, scaleYWord) == 0x84);
static_assert(offsetof(FEList, currentColumn) == 0x88);
static_assert(offsetof(FEList, currentRow) == 0x8c);
static_assert(offsetof(FEList, cells) == 0x90);
static_assert(offsetof(FEList, unk_94) == 0x94);
static_assert(offsetof(FEList, unk_98) == 0x98);
static_assert(offsetof(FEList, unk_9c) == 0x9c);
static_assert(offsetof(FEList, unk_a0) == 0xa0);
static_assert(offsetof(FEList, unk_a4) == 0xa4);
static_assert(offsetof(FEList, unk_a8) == 0xa8);

}  // namespace nfs::frontend
