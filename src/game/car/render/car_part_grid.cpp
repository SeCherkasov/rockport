#include "game/car/render/car_part_grid.h"
#include "core/hook.h"

namespace nfs::attrib {
void* NFS_THISCALL GetValuePtr(void*, unsigned key, int index);
void* DefaultValuePtr(unsigned bytes);
}
namespace nfs::car {
namespace {
using PartFloat = float __attribute__((may_alias));
template<class T> T Held(T value) {
    asm volatile("" : "+r"(value) : : "memory");
    return value;
}
volatile CarPartWord& Word(unsigned address) {
    return *reinterpret_cast<volatile CarPartWord*>(address);
}
unsigned char LowByte(const volatile CarPartWord& word) {
    return *reinterpret_cast<const volatile unsigned char*>(&word);
}
struct __attribute__((may_alias)) PartVariant {
    CarPartWord unk_00;
    volatile CarPartWord selection;
    volatile CarPartWord cachedIndex;
};
static_assert(sizeof(PartVariant) == 12);
static_assert(offsetof(PartVariant, selection) == 4);
static_assert(offsetof(PartVariant, cachedIndex) == 8);
}
struct __attribute__((may_alias)) CarPartFrameData {
    unsigned char unk_000[0x17ac];
    unsigned char attributes[8];
    volatile CarPartWord* volatile rows;
};
static_assert(offsetof(CarPartFrameData, rows) == 0x17b4);

bool CarPartRows::CopyPosition(volatile CarPartRowArguments& incoming) {
    auto* owner = Held(this);
    auto* data = Held(owner->frameData);
    if (data == nullptr) return false;
    auto* output = Held(reinterpret_cast<volatile CarPartWord*>(incoming.output));
    if (output == nullptr) return false;
    auto* rows = Held(data->rows);
    const unsigned index = Held(incoming.index);
    const unsigned address = reinterpret_cast<unsigned>(rows) + (index + 1u) * 16u;
    // Keep the four alternating raw reads/stores, including the temporary W.
    output[0] = Word(address);
    output[1] = Word(address + 4u);
    output[2] = Word(address + 8u);
    output[3] = Word(address + 12u);
    auto* currentData = Held(owner->frameData);
    void* delta = attrib::GetValuePtr(currentData->attributes, 0x8d5beb72u,
                                    static_cast<int>(index >> 1));
    if (delta == nullptr) delta = attrib::DefaultValuePtr(4);
    // Native loads delta before publishing W, then adds the freshly read Z.
    asm volatile("flds (%1)\n\t"
                 "movl $0x3f800000,12(%0)\n\t"
                 "fadds 8(%0)\n\t"
                 "fstps 8(%0)"
                 : : "r"(output), "r"(delta) : "st", "memory");
    return true;
}

bool CarPartRows::CopyExtent(volatile CarPartRowArguments& incoming) {
    auto* data = Held(frameData);
    if (data == nullptr) return false;
    auto* rows = Held(data->rows);
    const unsigned index = Held(incoming.index);
    const unsigned address = reinterpret_cast<unsigned>(rows) + (index + 1u) * 16u;
    volatile CarPartWord copy[4];
    copy[0] = Word(address);
    copy[1] = Word(address + 4u);
    const unsigned third = Held(Word(address + 8u));
    copy[3] = Word(address + 12u);
    auto* output = Held(reinterpret_cast<volatile PartFloat*>(incoming.output));
    // FLDS/FSTPS preserves native invalid/quieting behavior, unlike a raw MOV.
    asm volatile("flds %1\n\tfstps %0" : "=m"(*output) : "m"(copy[3]) : "st", "memory");
    copy[2] = third;
    return true;
}

unsigned CarPartGrid::CellAddress(unsigned row, unsigned column) const {
    return reinterpret_cast<unsigned>(this) + 0xb84u + (row + column * 5u) * 4u;
}

int CarPartGrid::SetRange(volatile CarPartRangeArguments& incoming) {
    auto* owner = Held(this);
    const unsigned bit = Held(LowByte(incoming.flag) == 0 ? 1u : 0u);
    int upper = Held(owner->lastRow);
    unsigned row = static_cast<unsigned>(Held(owner->firstRow));
    if (static_cast<int>(row) > upper) return upper;
    const unsigned first = Held(incoming.firstColumn);
    do {
        const unsigned last = Held(incoming.lastColumn);
        if (first <= last) {
            unsigned cell = owner->CellAddress(row, first);
            unsigned remaining = last - first + 1u;
            do {
                // The native integer-address guard also covers wrap to zero.
                if (cell != 0) {
                    const unsigned part = Held(Word(cell) & ~3u);
                    if (part != 0) Word(cell) = part | bit;
                }
                cell += 20u;
            } while (--remaining != 0);
        }
        upper = Held(owner->lastRow);
        ++row;
    } while (static_cast<int>(row) <= upper);
    return upper;
}

unsigned CarPartGrid::FindPart(int column) {
    if (column > 76) return 0;
    const unsigned row = static_cast<unsigned>(Held(firstRow));
    const unsigned part = Held(Word(CellAddress(row, static_cast<unsigned>(column))) & ~3u);
    return part == 0 ? 0 : Word(part + 8u);
}

unsigned CarPartGrid::SetColumn(volatile CarPartColumnArguments& incoming) {
    auto* owner = Held(this);
    const int column = static_cast<int>(Held(incoming.column));
    unsigned result = 0;
    if (column > 76) return result;
    unsigned row = static_cast<unsigned>(Held(owner->firstRow));
    if (static_cast<int>(row) > Held(owner->lastRow)) return result;
    unsigned cell = owner->CellAddress(row, static_cast<unsigned>(column));
    do {
        const unsigned bit = Held(LowByte(incoming.flag) != 0 ? 1u : 0u);
        const unsigned part = Held(Word(cell) & ~3u);
        Word(cell) = part | bit;
        if (static_cast<int>(row) == Held(owner->firstRow) && part != 0)
            result = Word(part + 8u);
        const int upper = Held(owner->lastRow);
        ++row;
        cell += 4u;
        if (static_cast<int>(row) > upper) break;
    } while (true);
    return result;
}

void CarPartGrid::SelectGlass(volatile CarGlassArguments& incoming) {
    const bool alternate = Held(LowByte(incoming.alternate)) != 0;
    const unsigned index = Held(incoming.index);
    auto* selection = reinterpret_cast<PartVariant*>(reinterpret_cast<unsigned>(this) +
                                                     0x23cu + index * 12u);
    const unsigned key = Held(alternate ? incoming.secondary : incoming.primary);
    if (selection->selection != key) {
        selection->selection = key;
        selection->cachedIndex = 0xffffffffu;
    }
}

namespace {
bool CopyPositionIncoming(CarPartRows* owner, volatile CarPartRowArguments* incoming) { return owner->CopyPosition(*incoming); }
bool CopyExtentIncoming(CarPartRows* owner, volatile CarPartRowArguments* incoming) { return owner->CopyExtent(*incoming); }
int SetRangeIncoming(CarPartGrid* owner, volatile CarPartRangeArguments* incoming) { return owner->SetRange(*incoming); }
unsigned SetColumnIncoming(CarPartGrid* owner, volatile CarPartColumnArguments* incoming) { return owner->SetColumn(*incoming); }
unsigned FindPartIncoming(CarPartGrid* owner, const volatile CarPartWord* incoming) { return owner->FindPart(static_cast<int>(*incoming)); }
void SelectGlassIncoming(CarPartGrid* owner, volatile CarGlassArguments* incoming) { owner->SelectGlass(*incoming); }
}

// These fronts borrow the original packet: row stores can alias its words,
// range/column flags stay fresh, and glass reads only the selected argument.
#define CAR_PART_FRONT(Name, Result, Formals, Helper, Bytes) \
__attribute__((naked)) Result NFS_THISCALL Name Formals { \
    asm volatile("leal 4(%%esp),%%eax\n\t" \
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t" \
                 "call %c[helper]\n\t" \
                 "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\t" \
                 "ret $" #Bytes : : [helper] "i"(&Helper) : "memory"); \
}
CAR_PART_FRONT(CopyCarPartPosition, bool, (CarPartRows*, int, float*), CopyPositionIncoming, 8)
CAR_PART_FRONT(CopyCarPartExtent, bool, (CarPartRows*, int, float*), CopyExtentIncoming, 8)
CAR_PART_FRONT(SetCarPartRange, int, (CarPartGrid*, unsigned char, unsigned, unsigned), SetRangeIncoming, 12)
CAR_PART_FRONT(SetCarPartColumn, unsigned, (CarPartGrid*, int, unsigned char), SetColumnIncoming, 8)
CAR_PART_FRONT(FindCarPart, unsigned, (CarPartGrid*, int), FindPartIncoming, 4)
CAR_PART_FRONT(SelectCarGlass, void, (CarPartGrid*, unsigned char, unsigned, unsigned, unsigned), SelectGlassIncoming, 16)
#undef CAR_PART_FRONT
}  // namespace nfs::car

NFS_BIND_CODE(0x00737ad0, nfs::car::CopyCarPartPosition);
NFS_DIAGNOSTIC_CODE(0x00737ad0, nfs::car::CopyCarPartPosition);
NFS_BIND_CODE(0x00737b60, nfs::car::CopyCarPartExtent);
NFS_DIAGNOSTIC_CODE(0x00737b60, nfs::car::CopyCarPartExtent);
NFS_BIND_CODE(0x00737c00, nfs::car::SetCarPartRange);
NFS_DIAGNOSTIC_CODE(0x00737c00, nfs::car::SetCarPartRange);
NFS_BIND_CODE(0x00737c80, nfs::car::SelectCarGlass);
NFS_DIAGNOSTIC_CODE(0x00737c80, nfs::car::SelectCarGlass);
NFS_BIND_CODE(0x00737cc0, nfs::car::FindCarPart);
NFS_DIAGNOSTIC_CODE(0x00737cc0, nfs::car::FindCarPart);
NFS_BIND_CODE(0x00737cf0, nfs::car::SetCarPartColumn);
NFS_DIAGNOSTIC_CODE(0x00737cf0, nfs::car::SetCarPartColumn);
