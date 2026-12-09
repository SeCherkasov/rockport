#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
unsigned char NFS_THISCALL VisitRowsUntilRefused_5b1560(void* self, void* visitor);
void CountAndMeasure_5b16f0(void* head, int* count, int* length);
void PackStringEntries_5b1780(void* head, int* count, int* offset, unsigned char* buffer);
}  // namespace nfs::frontend
namespace nfs::memory {
unsigned HeapLargestFreeBlock(unsigned flags);
void* HeapAlloc(unsigned size, unsigned flags);
}  // namespace nfs::memory



// 0x005B1910, 298 bytes, thiscall -- bare `ret`, no stack words, `this` in ecx
// (`mov ebx,ecx` at 0x005B192A). It answers the block it built, or a null when
// there is nothing to build. No caller in the image reaches it directly; the
// seed is `after-padding`.
//
// The head is an SEH frame -- `push -1; push 0x873EA0; mov fs:0,esp` -- and
// its try level lives at the return address minus four, set to 0 at 0x005B196B
// and to 1 at 0x005B1A1B. The module is built without exceptions, so the frame
// is not reproduced; the precedent is src/game/attrib/legacy/create.cpp. The 0x24
// bytes of `sub esp,0x24` hold everything else: the two counters at the return
// address minus 0x30 and minus 0x2C, the three-word visitor at minus 0x28 and
// the four-word visitor at minus 0x1C. That is exactly 36 bytes, which is how
// the reserve is accounted for.
//
// The pass is made twice over the same list, self+0x5C.
//
// First 0x005B16F0 counts the entries and adds up the room their names need,
// and the visitor with the table at 0x008A2CC0 -- carrying the addresses of
// both counters -- is walked over the object's own rows by 0x005B1560 so that
// they are counted too. A count of zero ends the body with a null.
//
// The block is then `length + count*8 + 4` bytes: a word for the count, eight
// bytes per entry and the names after them. It comes from the heap with the
// flags word at 0x008F578C reduced to its low nibble and 0x400 added, and the
// pool is only asked for when 0x00464080 says it still has more than the size
// plus 0x40 free -- a signed comparison, `jle` at 0x005B19B3.
//
// The second pass writes: the count goes in the first word, the running offset
// starts at `size - length` (that is the header, `count*8 + 4`), the counter
// is put back to zero, 0x005B1780 packs the list and the visitor with the
// table at 0x008A2CC8 -- the same two addresses plus the block -- packs the
// rows.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The two stack visitors. Only the first word is a table; the rest is what
// the body puts there.
struct CountVisitor {
    unsigned table;
    int* count;
    int* length;
};

struct PackVisitor {
    unsigned table;
    int* count;
    int* offset;
    void* buffer;
};

// 0x005B16F0 and 0x005B1780: cdecl, bare `ret`. Ours as
// nfs::frontend::CountAndMeasure_5b16f0 and
// nfs::frontend::PackStringEntries_5b1780.
using CountFn = void(void* head, int* count, int* length);
using PackFn = void(void* head, int* count, int* offset,
                    unsigned char* buffer);

// 0x005B1560: thiscall, `ret 0x4`. Ours as
// nfs::frontend::VisitRowsUntilRefused_5b1560.
using VisitFn = unsigned char NFS_THISCALL(void* self, void* visitor);

// 0x00464080 and 0x00465A70: cdecl, bare `ret`. Ours as
// nfs::memory::HeapLargestFreeBlock and nfs::memory::HeapAlloc.
using LargestFreeFn = unsigned(unsigned flags);
using HeapAllocFn = void*(unsigned size, unsigned flags);

// 0x008F578C reduced the way the original reduces it.
unsigned AllocFlags(unsigned size) {
    unsigned chosen = 0u;
    const unsigned configured = NFS_OBJ(data_008F578C);
    if (configured != 0xffffffffu) {
        const int largest = static_cast<int>(
            ::nfs::Named<LargestFreeFn>(&::nfs::memory::HeapLargestFreeBlock)(configured));
        if (largest > static_cast<int>(size + 0x40u)) {
            chosen = NFS_OBJ(data_008F578C);
        }
    }
    return (chosen & 0xfu) | 0x400u;
}

}  // namespace

void* NFS_THISCALL PackStringTable_5b1910(void* self) {
    int count = 0;
    int length = 0;
    ::nfs::Named<CountFn>(&::nfs::frontend::CountAndMeasure_5b16f0)(At<void*>(self, 0x5c), &count, &length);

    CountVisitor counting;
    counting.table = NFS_AT(rdata_008A2CA4, 0x1c);
    counting.count = &count;
    counting.length = &length;
    ::nfs::Named<VisitFn>(&::nfs::frontend::VisitRowsUntilRefused_5b1560)(self, &counting);

    if (count == 0) {
        return nullptr;
    }

    const unsigned size =
        static_cast<unsigned>(length) + static_cast<unsigned>(count) * 8u + 4u;
    unsigned char* const block = static_cast<unsigned char*>(
        ::nfs::Named<HeapAllocFn>(&::nfs::memory::HeapAlloc)(size, AllocFlags(size)));

    At<int>(block, 0x0) = count;

    int offset = static_cast<int>(size) - length;
    count = 0;
    ::nfs::Named<PackFn>(&::nfs::frontend::PackStringEntries_5b1780)(At<void*>(self, 0x5c), &count, &offset,
                                       block);

    PackVisitor packing;
    packing.table = NFS_AT(rdata_008A2CA4, 0x24);
    packing.count = &count;
    packing.offset = &offset;
    packing.buffer = block;
    ::nfs::Named<VisitFn>(&::nfs::frontend::VisitRowsUntilRefused_5b1560)(self, &packing);

    return block;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005b1910, nfs::frontend::PackStringTable_5b1910);
NFS_DIAGNOSTIC_CODE(0x005b1910, nfs::frontend::PackStringTable_5b1910);
