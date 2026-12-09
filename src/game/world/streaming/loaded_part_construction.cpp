#include "game/car/parts/car_part_texture_names.h"
#include "game/world/legacy/loadedcar.h"
#include "game/world/legacy/loadedskin.h"
#include "game/world/legacy/loadedwheel.h"
#include "game/car/render/car_part_name_resolver.h"
#include "game/string/string.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::world {
void* NFS_THISCALL Lookup10c98090_74d0d0(const void*);

struct __attribute__((may_alias)) LoadedPartArguments {
    void* volatile ride;
    void* volatile car;
    void* volatile extra;
};
struct __attribute__((may_alias)) LoadedWheelArguments {
    void* volatile ride;
    volatile unsigned char alternate;
    unsigned char unk_05[3];
};
static_assert(sizeof(LoadedPartArguments) == 12);
static_assert(offsetof(LoadedPartArguments, extra) == 8);
static_assert(sizeof(LoadedWheelArguments) == 8);
static_assert(offsetof(LoadedWheelArguments, alternate) == 4);

namespace {
using Word = unsigned __attribute__((may_alias));
using Half = unsigned short __attribute__((may_alias));
using Byte = unsigned char __attribute__((may_alias));

volatile Word& WordAt(void* base, unsigned offset) {
    return *reinterpret_cast<volatile Word*>(static_cast<unsigned char*>(base) + offset);
}
unsigned ReadWord(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile Word*>(static_cast<const unsigned char*>(base) + offset);
}
void StoreByte(void* base, unsigned offset, unsigned char value) {
    *reinterpret_cast<volatile Byte*>(static_cast<unsigned char*>(base) + offset) = value;
}
unsigned ReadHalf(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile Half*>(static_cast<const unsigned char*>(base) + offset);
}
unsigned ReadByte(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile Byte*>(static_cast<const unsigned char*>(base) + offset);
}

void InitializeCarRecord(LoadedCar* self, const volatile LoadedPartArguments& args) {
    void* ride = args.ride;
    WordAt(self, 0x0c) = reinterpret_cast<unsigned>(ride);
    WordAt(self, 0x18) = 0;
    WordAt(self, 0x08) = ReadWord(ride, 0);
    // These original cells are read only after the preceding record stores.
    WordAt(self, 0x10) = reinterpret_cast<unsigned>(args.car);
    WordAt(self, 0x14) = reinterpret_cast<unsigned>(args.extra);
    WordAt(self, 0x1c) = 0;
}

void InitializeSkinRecord(LoadedSkin* self, const volatile LoadedPartArguments& args) {
    void* ride = args.ride;
    void* extra = args.extra;
    WordAt(self, 0x08) = reinterpret_cast<unsigned>(ride);
    void* car = args.car;
    WordAt(self, 0x10) = reinterpret_cast<unsigned>(extra);
    WordAt(self, 0x14) = reinterpret_cast<unsigned>(car);
    StoreByte(self, 0x0c, 0);
    StoreByte(self, 0x0d, 0);
    StoreByte(self, 0x0e, 0);
    WordAt(self, 0x18) = 0;
    WordAt(self, 0x1c) = 0;
    WordAt(self, 0x20) = 0;
    ZeroWordsBlock(static_cast<void*>(reinterpret_cast<unsigned char*>(self) + 0x24), 0x57);
    WordAt(self, 0x180) = 0;
    ZeroWordsBlock(static_cast<void*>(reinterpret_cast<unsigned char*>(self) + 0x184), 0x57);
}

void PrepareWheelRange(LoadedWheel* self, void* ride, unsigned char alternate) {
    WordAt(self, 0x08) = 0;
    WordAt(self, 0x0c) = 0;
    WordAt(self, 0x10) = 0;
    WordAt(self, 0x14) = 0;
    WordAt(self, 0x18) = 0;
    WordAt(self, 0x1c) = 0;
    const unsigned firstOffset = alternate != 0 ? 0x10 : 0x08;
    WordAt(self, 0x74) = ReadWord(ride, firstOffset);
    WordAt(self, 0x78) = ReadWord(ride, firstOffset + 4);
    // Twenty-one physical slots, retaining native forward store order.
    for (unsigned offset = 0x20; offset != 0x74; offset += 4) {
        WordAt(self, offset) = 0;
    }
}

void MarkWheelUnavailable(LoadedWheel* self) {
    WordAt(self, 0x08) = 2;
    WordAt(self, 0x0c) = 2;
    WordAt(self, 0x10) = 2;
}

bool DescribeWheelPart(LoadedWheel* self, void* part) {
    WordAt(self, 0x1c) = reinterpret_cast<unsigned>(part);
    const unsigned high = ReadHalf(part, 2);
    const unsigned low = ReadHalf(part, 0);
    WordAt(self, 0x14) = (high << 16) | low;
    WordAt(self, 0x18) = reinterpret_cast<unsigned>(Lookup10c98090_74d0d0(part));
    const unsigned kindIndex = ReadByte(part, 7);
    const unsigned table = *reinterpret_cast<const volatile Word*>(NFS_AT(bss_009B09C4));
    const unsigned kind = ReadWord(reinterpret_cast<const void*>(table), kindIndex * 4);
    return kind == str::Hash(reinterpret_cast<const char*>(NFS_AT(rdata_008B5054)));
}

void ComposeWheelNames(LoadedWheel* self, void* part) {
    int index = static_cast<int>(ReadWord(self, 0x74));
    int last = static_cast<int>(ReadWord(self, 0x78));
    if (index <= last) {
        unsigned destination = reinterpret_cast<unsigned>(self) + 0x20u + static_cast<unsigned>(index) * 4u;
        __asm__ __volatile__("" : "+r"(destination) : : "memory");
        do {
            const unsigned name = car::CarPartNameResolver::ForPart(
                static_cast<const car::CarPart*>(part), 0u, static_cast<unsigned>(index));
            *reinterpret_cast<volatile Word*>(destination) = name;
            last = static_cast<int>(ReadWord(self, 0x78));
            index = static_cast<int>(static_cast<unsigned>(index) + 1u);
            destination += 4;
        } while (index <= last);
    }
    // Both the bound and the seed may change through the slot callbacks.
    const unsigned seed = ReadWord(self, 0x18);
    if (seed != 0) {
        WordAt(self, 0x34) = str::HashSeeded(
            reinterpret_cast<const char*>(NFS_AT(wheelTextureSuffix)), seed);
    }
}
}  // namespace

LoadedCar* LoadedCar::ConstructIncoming(LoadedCar* self, const volatile LoadedPartArguments* args) {
    __asm__ __volatile__("" : "+r"(self), "+r"(args) : : "memory");
    InitializeCarRecord(self, *args);
    return self;
}
LoadedSkin* LoadedSkin::ConstructIncoming(LoadedSkin* self, const volatile LoadedPartArguments* args) {
    __asm__ __volatile__("" : "+r"(self), "+r"(args) : : "memory");
    InitializeSkinRecord(self, *args);
    return self;
}
LoadedWheel* LoadedWheel::ConstructIncoming(LoadedWheel* self, const volatile LoadedWheelArguments* args) {
    __asm__ __volatile__("" : "+r"(self), "+r"(args) : : "memory");
    const unsigned char alternate = args->alternate;
    void* ride = args->ride;
    PrepareWheelRange(self, ride, alternate);
    void* part = reinterpret_cast<void*>(ReadWord(ride, 0x150));
    if (part == nullptr || !DescribeWheelPart(self, part)) {
        MarkWheelUnavailable(self);
        return self;
    }
    ComposeWheelNames(self, part);
    return self;
}

__attribute__((naked, noinline)) LoadedCar* NFS_THISCALL
LoadedCar::Construct(LoadedCar*, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 :: "i"(&LoadedCar::ConstructIncoming) : "memory");
}
__attribute__((naked, noinline)) LoadedSkin* NFS_THISCALL
LoadedSkin::Construct(LoadedSkin*, void*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 :: "i"(&LoadedSkin::ConstructIncoming) : "memory");
}
__attribute__((naked, noinline)) LoadedWheel* NFS_THISCALL
LoadedWheel::Construct(LoadedWheel*, void*, unsigned char) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
                 :: "i"(&LoadedWheel::ConstructIncoming) : "memory");
}
}  // namespace nfs::world

NFS_BIND_CODE(0x007483e0, nfs::world::LoadedCar::Construct);
NFS_DIAGNOSTIC_CODE(0x007483e0, nfs::world::LoadedCar::Construct);
NFS_BIND_CODE(0x00748380, nfs::world::LoadedSkin::Construct);
NFS_DIAGNOSTIC_CODE(0x00748380, nfs::world::LoadedSkin::Construct);
NFS_BIND_CODE(0x00752940, nfs::world::LoadedWheel::Construct);
NFS_DIAGNOSTIC_CODE(0x00752940, nfs::world::LoadedWheel::Construct);
