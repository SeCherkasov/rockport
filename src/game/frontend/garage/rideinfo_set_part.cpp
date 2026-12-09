#include "game/car/original_data/car_resource_slots.h"
#include "game/car/parts/carpart.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/rideinfo.h"
#include "game/frontend/garage/carpart_catalogue.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend
namespace nfs::str {
int Format(char* destination, const char* format, ...);
unsigned Hash(const char* text);
unsigned HashSeeded(const char* text, unsigned seed);
}  // namespace nfs::str



// RideInfo, zFe.obj.

// 0x00756E90 -- RideInfo::SetPart (the name is `data/symbols.txt`'s, from
// src/Speed/Indep/Src/World/CarInfo.cpp). thiscall, `ret 0xC`: the slot, the
// part, and a byte saying whether to refresh the ride afterwards. It answers
// whatever the slot held before.
//
// The opening is a jump table: `lea eax,[ecx-0x17]; cmp eax,0x34; ja` bounds
// the slot to 0x17..0x4B, the byte table at 0x0075720C picks one of three arms
// and the word table at 0x00757200 holds their addresses. Read out of the
// image, the byte table is
//
//     slot 0x17                      -> 0x00756EC5, the rebuild arm
//     slots 0x2E..0x33, 0x43,
//           0x48..0x4B               -> 0x00756EB7, answer the slot, store
//                                      nothing
//     every other slot in range,
//     and every slot out of it       -> 0x007571B2, store and answer
//
// -- which is what the switch below spells out. The middle arm is the read-only
// one: it returns before the store and before the refresh, which is how the
// six damage slots and the four decal slots are protected from being written
// by hand while the rebuild arm owns them.
//
// The rebuild arm is slot 0x17, the body shell. A null part clears all ten
// dependent slots. A real one rebuilds them by name: the model's own record
// (0x009B09D8 plus 0xD0 per model) and the kit number are printed into
// `%s_KIT%02d_`, that prefix is hashed, and each of the ten names is hashed on
// top of it and looked up in the catalogue at 0x009B26A8 through 0x00747C40.
// The prefix is built TWICE, once for the damage names and once for the decal
// names, and the kit is re-read from the part each time -- the original does
// not hold either across the six calls in between.
//
// The kit number comes from the group table: the part's group at +0xA indexes
// a short table at +0x14 of 0x009B09D4 whose first entry is a count and whose
// following entries index an array of eight-byte rows at +0x1C. The row whose
// first word is 0x796C0CB0 carries the kit in its second. The `test ecx,ecx`
// at 0x007571D9 guards a row pointer that is null only when the array base is,
// and it is kept because the original keeps it.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T Global(unsigned address) {
    return *reinterpret_cast<const T*>(address);
}

const char* Text(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// 0x004647C0 -- bSPrintf, cdecl and variadic, bare `ret`.
using SPrintfFn = int(char* destination, const char* format, ...);
// 0x00460BF0 -- bStringHash, cdecl, one argument.
using HashFn = unsigned(const char* text);
// 0x00460C20 -- the same hash continued from a seed, cdecl, two arguments.
using HashFromFn = unsigned(const char* text, unsigned seed);
// 0x00747C40 -- thiscall, `ret 0x14`; ours, so it is reached at its address.
using LookUpPartFn = void* NFS_THISCALL(void* catalogue, int model, int slot,
                                        unsigned key, void* cursor,
                                        int variant);
// 0x007517D0 -- frontend::RideInfo::UpdatePartsEnabled.

// The kit number carried by a part, or zero when it carries none.
__attribute__((always_inline)) inline int KitOf(void* part) {
    const unsigned short group = static_cast<unsigned short>(static_cast<::nfs::car::CarPart*>(part)->field_a);
    if (group == 0xffffu) {
        return 0;
    }
    void* const table = Global<void*>(NFS_AT(bss_009B09D4));
    const short* const index = At<const short*>(table, 0x14);
    const int count = index[group];
    if (count <= 0) {
        return 0;
    }
    const unsigned rows = At<unsigned>(table, 0x1c);
    const short* cursor = index + group + 1;
    for (int i = 0; i < count; ++i, ++cursor) {
        const unsigned row =
            rows + static_cast<unsigned>(static_cast<int>(*cursor) * 8);
        if (*reinterpret_cast<const unsigned*>(row) == 0x796c0cb0u) {
            if (row == 0) {
                return 0;
            }
            return *reinterpret_cast<const int*>(row + 4u);
        }
    }
    return 0;
}

// The `%s_KIT%02d_` prefix, hashed. Inlined by force: the original spells
// both copies out and makes no call of its own here.
__attribute__((always_inline)) inline unsigned PrefixHash(void* self, void* part, char* text) {
    const int kit = KitOf(part);
    unsigned char* const record =
        Global<unsigned char*>(NFS_AT(bss_009B09D8)) + At<int>(self, 0) * 0xd0;
    ::nfs::Named<SPrintfFn>(&::nfs::str::Format)(text, Text(NFS_AT(rdata_008B50B0)), record, kit);
    return ::nfs::Named<HashFn>(&::nfs::str::Hash)(text);
}

__attribute__((always_inline)) inline void* LookUp(void* self, int slot, const char* name, unsigned prefix) {
    const unsigned key = ::nfs::Named<HashFromFn>(&::nfs::str::HashSeeded)(name, prefix);
    return ::nfs::Named<LookUpPartFn>(&::nfs::frontend::CarPartDatabase_NewGetCarPart)(
        reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)), At<int>(self, 0), slot, key,
        nullptr, -1);
}

}  // namespace

namespace {
struct __attribute__((may_alias)) SetPartArguments {
    volatile int slot;
    void* volatile part;
    volatile unsigned char refresh;
};

__attribute__((noinline, noipa, force_align_arg_pointer))
void* SetPartBorrowed(RideInfo* self, SetPartArguments* incoming) {
    const int slot = incoming->slot;
    void* initialPart = nullptr;
    auto* const ride = self;
    int finalSlot = slot;

    switch (slot) {
        case 0x2e:
        case 0x2f:
        case 0x30:
        case 0x31:
        case 0x32:
        case 0x33:
        case 0x43:
        case 0x48:
        case 0x49:
        case 0x4a:
        case 0x4b:
            return At<void*>(self, 0x48u + static_cast<unsigned>(slot) * 4u);

        case 0x17:
            initialPart = incoming->part;
            if (initialPart == nullptr) {
                ride->field_100 = nullptr;
                ride->field_10c = nullptr;
                ride->field_104 = nullptr;
                ride->field_108 = nullptr;
                ride->field_110 = nullptr;
                ride->field_114 = nullptr;
                ride->field_168 = nullptr;
                ride->field_16c = nullptr;
                ride->field_170 = nullptr;
                ride->field_174 = nullptr;
            } else {
                char text[0x40];

                unsigned prefix = PrefixHash(self, initialPart, text);
                ride->field_100 =
                    LookUp(self, 0x2e, Text(NFS_AT(rdata_008B3ECC)), prefix);
                ride->field_10c =
                    LookUp(self, 0x31, Text(NFS_AT(rdata_008B3E94)), prefix);
                ride->field_104 =
                    LookUp(self, 0x2f, Text(NFS_AT(rdata_008B3EB8)), prefix);
                ride->field_108 =
                    LookUp(self, 0x30, Text(NFS_AT(rdata_008B3EA4)), prefix);
                ride->field_110 =
                    LookUp(self, 0x32, Text(NFS_AT(rdata_008B3E80)), prefix);
                ride->field_114 =
                    LookUp(self, 0x33, Text(NFS_AT(rdata_008B3E6C)), prefix);

                prefix = PrefixHash(self, initialPart, text);
                void* const leftDoor =
                    LookUp(self, 0x48, Text(NFS_AT(rdata_008B3D40)), prefix);
                void* const rightDoor =
                    LookUp(self, 0x49, Text(NFS_AT(rdata_008B3D20)), prefix);
                void* const leftQuarter =
                    LookUp(self, 0x4a, Text(NFS_AT(rdata_008B3D00)), prefix);
                void* const rightQuarter =
                    LookUp(self, 0x4b, Text(NFS_AT(rdata_008B3CE0)), prefix);
                finalSlot = incoming->slot;
                ride->field_168 = leftDoor;
                ride->field_16c = rightDoor;
                ride->field_170 = leftQuarter;
                ride->field_174 = rightQuarter;
            }
            break;

        default:
            break;
    }

    void* const finalPart = slot == 0x17 && initialPart == nullptr
                                ? initialPart
                                : incoming->part;
    const unsigned char finalRefresh = incoming->refresh;
    const unsigned offset = 0x48u + static_cast<unsigned>(finalSlot) * 4u;
    void* const previous = At<void*>(self, offset);
    At<void*>(self, offset) = finalPart;
    if (finalRefresh != 0) {
        RideInfo::UpdatePartsEnabled(self);
    }
    return previous;
}
}  // namespace

// 0x00756E90, 880 bytes. thiscall, `ret 0xc`.
__attribute__((naked, noipa))
void* NFS_THISCALL RideInfo::SetPart(RideInfo*, int, void*, char) {
    asm volatile("leal 4(%%esp), %%eax\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "add $8, %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
                 "ret $12"
                 :
                 : "i"(&SetPartBorrowed)
                 : "memory");
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00756e90, nfs::frontend::RideInfo::SetPart);
NFS_DIAGNOSTIC_CODE(0x00756e90, nfs::frontend::RideInfo::SetPart);
