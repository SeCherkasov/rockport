#pragma once
#include "core/original.h"
#include <cstddef>

namespace nfs::car {
using CarPartWord = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) CarPartRowArguments {
    volatile CarPartWord index;
    volatile CarPartWord output;
};
struct __attribute__((may_alias)) CarPartRangeArguments {
    volatile CarPartWord flag;
    volatile CarPartWord firstColumn;
    volatile CarPartWord lastColumn;
};
struct __attribute__((may_alias)) CarPartColumnArguments {
    volatile CarPartWord column;
    volatile CarPartWord flag;
};
struct __attribute__((may_alias)) CarGlassArguments {
    volatile CarPartWord alternate;
    volatile CarPartWord index;
    volatile CarPartWord primary;
    volatile CarPartWord secondary;
};
static_assert(sizeof(CarPartRowArguments) == 8);
static_assert(sizeof(CarPartRangeArguments) == 12);
static_assert(sizeof(CarPartColumnArguments) == 8);
static_assert(sizeof(CarGlassArguments) == 16);
struct CarPartFrameData;
// Borrowed mount-row source. The frame data is reloaded after the raw copy.
struct __attribute__((may_alias)) CarPartRows {
    unsigned char unk_000[0x318];
    CarPartFrameData* volatile frameData;
    bool CopyPosition(volatile CarPartRowArguments& incoming);
    bool CopyExtent(volatile CarPartRowArguments& incoming);
};
static_assert(offsetof(CarPartRows, frameData) == 0x318);
// Borrowed CarRenderInfo part grid: five LOD rows for each of 77 columns.
struct __attribute__((may_alias)) CarPartGrid {
    unsigned char unk_000[0xb84];
    volatile CarPartWord cells[77 * 5];
    unsigned char unk_1188[0x4a0];
    volatile int firstRow;
    volatile int lastRow;
    int SetRange(volatile CarPartRangeArguments& incoming);
    unsigned SetColumn(volatile CarPartColumnArguments& incoming);
    unsigned FindPart(int column);
    void SelectGlass(volatile CarGlassArguments& incoming);
private:
    unsigned CellAddress(unsigned row, unsigned column) const;
};
static_assert(offsetof(CarPartGrid, cells) == 0xb84);
static_assert(offsetof(CarPartGrid, firstRow) == 0x1628);
static_assert(offsetof(CarPartGrid, lastRow) == 0x162c);

bool NFS_THISCALL CopyCarPartPosition(CarPartRows*, int index, float* output);
bool NFS_THISCALL CopyCarPartExtent(CarPartRows*, int index, float* output);
int NFS_THISCALL SetCarPartRange(CarPartGrid*, unsigned char flag, unsigned first, unsigned last);
unsigned NFS_THISCALL SetCarPartColumn(CarPartGrid*, int column, unsigned char flag);
unsigned NFS_THISCALL FindCarPart(CarPartGrid*, int column);
void NFS_THISCALL SelectCarGlass(CarPartGrid*, unsigned char alternate, unsigned index, unsigned primary, unsigned secondary);
}  // namespace nfs::car
