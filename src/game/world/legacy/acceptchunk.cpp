#include "game/car/original_data/car_resource_slots.h"
#include "game/world/vehicles/vehicle_chunk_publication.h"
#include "core/hook.h"
#include "game/car/parts/carpart.h"
#include "game/car/parts/carparttable.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// A thirty-fourth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x00756A90, the chunk acceptor of the vinyl/part registry.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

int& Dword(unsigned char* at) { return *reinterpret_cast<int*>(at); }

// The base of one of the registry's tables. The barrier is not decoration: the
// original reaches the counter as `[reg+4]` off a base it holds in a register,
// and without it GCC folds the base and the four into one literal on the path
// where `step` is nought -- ten of them in this body. `make consts` then sees
// ten addresses the original never mentions, and the check that exists to
// catch a base written four bytes wrong has to be told to ignore exactly the
// shape it was built for.
inline ::nfs::copy::Bss_009B26A8_14* Table(unsigned address) {
    auto* place = reinterpret_cast<::nfs::copy::Bss_009B26A8_14*>(address);
    __asm__("" : "+r"(place));
    return place;
}

// 0x0074D070, bare `ret`, no stack arguments, `mov ax,WORD PTR [ecx+0xa]`
// first -- thiscall on a part record. The same registry walk that 0x00753320
// runs inline, with the key fixed at 0xEBB03E66: the slot short at +0x0A
// indexes the bucket array at registry+0x14, the shorts after the bucket
// length index the eight-byte records at registry+0x1C, and the answer is the
// value at +0x04 of the record whose key matches. Zero when the slot is
// 0xFFFF, when the bucket is empty, or when nothing matches.
using LookupFn = unsigned NFS_THISCALL(void* record);

// The nineteen bytes at 0x00756E64, read out of the image: the low five bits
// of the record's byte +0x05 select one of five shapes through them.
const unsigned char kShapeOfSlot[19] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0,
                                        1, 0, 0, 1, 0, 2, 3, 4, 3};

}  // namespace

// 0x00756A90, bare `ret` and its one argument read at [esp+0x18] with four
// bytes of prologue below it -- cdecl, one argument, answering one when the
// chunk was understood and zero when it was not. It sits in the table at
// 0x008F7DD8, but it is not a thiscall: nothing reads ecx and the `ret` takes
// nothing off the stack, so that table holds plain function pointers.
//
// It is handed a chunk header -- a four-byte identifier at +0x00 and a
// four-byte payload length at +0x04 -- and files the payload away in globals.
// Five identifiers are understood; anything else is refused.
//
//   0x00034600  the arena. The pointer is rounded up past the header to the
//               next sixteen: `(chunk + 0x17) & ~0xF`;
//   0x00034608  a single table, remembered at 0x009B09E0;
//   0x00034609  a pair 0x80 apart, at 0x009B09E4 and 0x009B09E8;
//   0x00034607  a pair 0x458 apart, plus the count that fits in what is left
//               of the payload, sixteen bytes to the entry, at 0x009B09F4;
//   0x80034602  the registry itself, below.
//
// The registry chunk carries six blocks nested one inside the next, each
// introduced by its own eight-byte header. The walk at 0x00756B32 steps
// through them by adding `length + 8` six times over, and the six resulting
// pointers are written into the header that the payload itself begins with --
// at +0x0C, +0x14, +0x1C, +0x24, +0x2C and +0x34 of the registry object,
// which is the chunk payload at +0x10. The object's +0x00 and +0x04 are
// pointed at itself, which is how an empty two-way list starts here; the tail
// then splices it into the list rooted at 0x009B26A8.
//
// Seven of those fields are also mirrored into the publication at
// 0x009B09BC..0x009B09D4, which is what the rest of the game reads.
//
// The loop at 0x00756BE1 is a walk over the bucket array that keeps nothing:
// its cursor is overwritten on the next instruction. It stays here, behind a
// barrier that keeps the compiler from folding it away, because it reads the
// same memory the original reads and a chunk that would fault in it must
// fault in the same place.
//
// Then two passes over the payload:
//
//   * the records at +0x2C, 0x18 bytes each and +0x30 of them, hold five
//     indices at +0x04..+0x14. Each index that is not -1 is turned into a
//     pointer into the table at 0x009B09BC. A record whose byte +0x00 is zero
//     is left alone;
//   * the records at +0x34, 0x0E bytes each and +0x38 of them, are filed into
//     the eleven three-entry tables between 0x009B26BC and 0x009B27AC. The
//     level is the top three bits of byte +0x05 less one, clamped to 0..2, and
//     picks the entry within a table. Which table is picked depends on the
//     tag at byte +0x04: 'L' looks the record up in the registry through
//     0x0074D070 and switches on the answer, 'O' switches on the low five bits
//     of byte +0x05 through the shape table above. Every other tag is
//     skipped.
//
// Each table entry is a pair: the first record that lands in it, and a count
// of everything that did. The count is raised even when the pointer was
// already taken, and the 'O' shape numbered 2 files into the second table
// only -- its first pointer stays at the zero the prologue left, so the first
// half of the pair is skipped.
int AcceptChunk_756a90(void* chunk) {
    unsigned char* const base = static_cast<unsigned char*>(chunk);
    const unsigned identifier = At<unsigned>(chunk, 0x00u);

    if (identifier == 0x34600u) {
        VehicleModelRecords() =
            reinterpret_cast<unsigned char*>(
                (reinterpret_cast<unsigned>(base) + 0x17u) & 0xfffffff0u);
        return 1;
    }
    volatile auto& tables = VehicleAuxiliaryTables();
    if (identifier == 0x34608u) {
        tables.byteTable = base + 8;
        return 1;
    }
    if (identifier == 0x34609u) {
        tables.pairedTableFirst = base + 8;
        tables.pairedTableSecond = base + 8 + 0x80;
        return 1;
    }
    if (identifier == 0x34607u) {
        tables.resourceTable = base + 8;
        tables.resourceEntries = base + 8 + 0x458;
        tables.resourceEntryCount =
            static_cast<unsigned>(At<int>(chunk, 0x04u) - 0x458) >> 4;
        return 1;
    }
    if (identifier != 0x80034602u) {
        return 0;
    }

    unsigned char* const second = base + At<int>(chunk, 0x0cu) + 0x10;
    unsigned char* const third = second + Dword(second + 4) + 8;
    unsigned char* const fourth = third + Dword(third + 4) + 8;
    unsigned char* const fifth = fourth + Dword(fourth + 4) + 8;
    unsigned char* const sixth = fifth + Dword(fifth + 4) + 8;
    unsigned char* const seventh = sixth + Dword(sixth + 4) + 8;

    void* const self = base + 0x10;
    At<unsigned char*>(self, 0x1cu) = fourth + 8;
    At<unsigned char*>(self, 0x34u) = seventh + 8;
    At<void*>(self, 0x00u) = self;
    At<void*>(self, 0x04u) = self;
    At<unsigned char*>(self, 0x0cu) = second + 8;
    At<unsigned char*>(self, 0x14u) = third + 8;
    At<unsigned char*>(self, 0x24u) = sixth + 8;
    At<unsigned char*>(self, 0x2cu) = fifth + 8;
    At<int>(self, 0x10u) = Dword(second + 4);

    // Preserve the order in which the original publishes these fields.
    volatile auto& publication = VehiclePartRegistry();
    publication.registry = self;
    publication.stringSlots = At<unsigned char*>(self, 0x0cu);
    publication.stringBytes = Dword(second + 4);
    publication.typeHashes = At<unsigned char*>(self, 0x24u);
    publication.typeCount = At<int>(self, 0x28u);
    publication.partRows = At<unsigned char*>(self, 0x34u);
    publication.attributeRows = At<unsigned char*>(self, 0x2cu);

    unsigned char* cursor = At<unsigned char*>(self, 0x14u);
    unsigned char* const stop = cursor + Dword(third + 4);
    while (cursor < stop) {
        cursor += *reinterpret_cast<short*>(cursor) * 2 + 2;
        asm volatile("" : "+r"(cursor));
    }

    for (unsigned entry = 0u; entry < At<unsigned>(self, 0x30u); ++entry) {
        unsigned char* const record =
            At<unsigned char*>(self, 0x2cu) + entry * 0x18u;
        if (record[0] == 0) {
            continue;
        }
        for (unsigned field = 0x04u; field <= 0x14u; field += 4u) {
            const int index = Dword(record + field);
            if (index == -1) {
                continue;  // the original skips just this field, not the rest
            }
            Dword(record + field) = static_cast<int>(
                reinterpret_cast<unsigned>(publication.stringSlots) +
                static_cast<unsigned>(index) * 4u);
        }
    }

    for (unsigned entry = 0u; entry < static_cast<::nfs::car::CarPartTablePrefix*>(self)->part_count; ++entry) {
        unsigned char* const record =
            ::nfs::car::CarPartAddress(
                static_cast<::nfs::car::CarPartTablePrefix*>(self)->parts, entry * 0x0eu);
        const int tag = reinterpret_cast<::nfs::car::CarPart*>(record)->field_4;
        const unsigned answer = ::nfs::CodeAt<LookupFn>(0x0074d070u)(record);

        const unsigned char packed = reinterpret_cast<::nfs::car::CarPart*>(record)->field_5;
        const unsigned slot = packed & 0x1fu;
        int level = static_cast<signed char>(packed >> 5) - 1;
        if (level <= 0) {
            level = 0;
        } else if (level > 2) {
            level = 2;
        }
        const unsigned step = static_cast<unsigned>(level) * 8u;

        ::nfs::copy::Bss_009B26A8_14* first = nullptr;
        ::nfs::copy::Bss_009B26A8_14* count = nullptr;

        if (tag == 0x4c) {
            switch (answer) {
                case 0x3437a52u: first = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[3].first)) + step); break;
                case 0x2daab07u: first = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[0].first)) + step); break;
                case 0xda27u:    first = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[12].first)) + step); break;
                case 0x3797533u: first = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[6].first)) + step); break;
                case 0x3e871f1u: first = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[9].first)) + step); break;
                case 0xd6640dffu: first = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[15].first)) + step); break;
                default: continue;
            }
        } else if (tag == 0x4f) {
            const unsigned shape = slot > 0x12u ? 0u : kShapeOfSlot[slot];
            switch (shape) {
                case 0: first = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[27].first)) + step); break;
                case 1: first = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[24].first)) + step); break;
                case 4: first = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[21].first)) + step); break;
                case 3: first = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[30].first)) + step); break;
                default: break;  // shape 2 leaves the first table alone
            }
            count = Table(NFS_ADDR(NFS_OBJ(carPartTableCatalog, .buckets[18].first)) + step);
        } else {
            continue;
        }

        if (first != nullptr) {
            if (first->first == nullptr) {
                first->first = record;
            }
            ++first->count;
        }
        if (count != nullptr) {
            if (count->first == nullptr) {
                count->first = record;
            }
            ++count->count;
        }
    }

    void* const head = NFS_OBJ(carPartTableCatalog, .previous);
    At<void*>(head, 0x00u) = self;
    NFS_OBJ(carPartTableCatalog, .previous) = self;
    static_cast<::nfs::car::CarPartTablePrefix*>(self)->previous = head;
    static_cast<::nfs::car::CarPartTablePrefix*>(self)->next = &NFS_OBJ(carPartTableCatalog, .next);

    ++NFS_OBJ(carPartTableCatalog, .table_count);
    NFS_OBJ(carPartTableCatalog, .part_count) += static_cast<::nfs::car::CarPartTablePrefix*>(self)->part_count;
    NFS_OBJ(carPartTableCatalog, .payload_bytes) += At<unsigned>(chunk, 0x04u);
    return 1;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00756a90, nfs::world::AcceptChunk_756a90);
NFS_DIAGNOSTIC_CODE(0x00756a90, nfs::world::AcceptChunk_756a90);
