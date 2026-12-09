#include "game/race/status/race_publication.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/attrib/database/attribute_class.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/runtime_memory.h"
#include "core/fill.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory { void bCloseMemoryPool(int index); }
namespace nfs::attrib {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template<class T> volatile T& Cell(void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}

// Candidate and incumbent use different native load orders. Addition wraps
// at DWORD width before the unsigned comparison; a tie keeps the incumbent.
unsigned CandidateBytes(void* record) {
    const unsigned middle = Cell<unsigned>(record, 0x24);
    const unsigned last = Cell<unsigned>(record, 0x30);
    const unsigned first = Cell<unsigned>(record, 0x14);
    return last + middle + first;
}
unsigned HeldBytes(void* record) {
    if (record == nullptr) return 0;
    const unsigned last = Cell<unsigned>(record, 0x30);
    asm volatile("" ::: "memory");
    const unsigned middle = Cell<unsigned>(record, 0x24);
    asm volatile("" ::: "memory");
    const unsigned first = Cell<unsigned>(record, 0x14);
    asm volatile("" ::: "memory");
    return last + middle + first;
}
void ConsiderBuffer(void* candidate, void*& held) {
    if (candidate == nullptr || (Cell<unsigned char>(candidate, 8) & 1u) != 0) return;
    if (held == nullptr) {
        held = candidate;
        return;
    }
    const unsigned candidateBytes = CandidateBytes(candidate);
    const unsigned heldBytes = HeldBytes(held);
    if (candidateBytes > heldBytes) held = candidate;
}

#define STORAGE_X87 "st", "st(1)", "st(2)", "st(3)", "st(4)", "st(5)", "st(6)", "st(7)"
#define STORAGE_FRAME const volatile unsigned anchor = 0

// These two allocations retain the first request while the second runs.
// The second size is reread after the first allocator has returned.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AllocateBufferPair(GameplayManager* manager, unsigned first, unsigned second) {
    STORAGE_FRAME;
    asm volatile("lea %[anchor], %%eax\n\tpush %%edi\n\t"
        "mov %%ebx, 0x3c(%%esi)\n\tcall %P[allocate]\n\t"
        "mov %%eax, 0x34(%%esi)\n\tpush 0x3c(%%esi)\n\t"
        "call %P[allocate]\n\tmov %%eax, 0x40(%%esi)\n\tadd $8, %%esp"
        : : "S"(manager), "D"(first), "b"(second), [anchor] "m"(anchor),
          [allocate] "i"(static_cast<void*(*)(unsigned)>(&memory::runtime::Allocate))
        : "eax", "ecx", "edx", "cc", "memory", STORAGE_X87);
}

// Retain the pool word while freeing its fresh block. Read the actual raw
// EAX from the accepted void free front without inventing a typed reply.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned CloseTransientPool(GameplayManager* manager) {
    STORAGE_FRAME;
    unsigned reply;
    asm volatile("lea %[anchor], %%eax\n\tpush 0x4c(%%esi)\n\t"
        "call %P[close]\n\tpush 0x50(%%esi)\n\tcall %P[free]\n\t"
        "add $8, %%esp\n\tmovl $0, 0x50(%%esi)\n\tmovl $0, 0x4c(%%esi)"
        : "=&a"(reply)
        : "S"(manager), [anchor] "m"(anchor),
          [close] "i"(&memory::bCloseMemoryPool), [free] "i"(&memory::HeapFree)
        : "ecx", "edx", "cc", "memory", STORAGE_X87);
    return reply;
}

// Native samples coreData before clearing classTableStorage, with the first
// free argument still pending. The final free's full EAX survives both clears.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
unsigned ReleaseLoadingTables(GameplayManager* manager) {
    STORAGE_FRAME;
    unsigned reply;
    asm volatile("lea %[anchor], %%eax\n\tpush 0x68(%%esi)\n\t"
        "call %P[free]\n\tmov 0x2c(%%esi), %%ecx\n\tpush %%ecx\n\t"
        "movl $0, 0x68(%%esi)\n\tcall %P[free]\n\tadd $8, %%esp\n\t"
        "movl $0, 0x2c(%%esi)"
        : "=&a"(reply)
        : "S"(manager), [anchor] "m"(anchor), [free] "i"(&memory::HeapFree)
        : "ecx", "edx", "cc", "memory", STORAGE_X87);
    return reply;
}
}  // namespace

unsigned GameplayManager::AllocateRuntimeBuffers() {
    void* const world = Global<void*>(::nfs::race::PublishedRaceDatabase::Address());
    void* first = nullptr;
    void* second = nullptr;
    unsigned remaining = Cell<unsigned>(world, 0x20);
    if (remaining != 0) {
        unsigned row = reinterpret_cast<unsigned>(Cell<void*>(world, 0x24)) + 0x14u;
        do {
            ConsiderBuffer(Cell<void*>(reinterpret_cast<void*>(row), 0), first);
            row += 0x1cu;
        } while (--remaining != 0);
    }

    const unsigned inlineCount = Cell<unsigned>(world, 0);
    const unsigned extraCount = Cell<unsigned>(world, 4);
    const unsigned total = extraCount + inlineCount;
    unsigned spilled = reinterpret_cast<unsigned>(world) + (4u - inlineCount) * 4u;
    unsigned offset = 0;
    for (unsigned index = 0; index < total; ++index) {
        void* holder;
        if (index < Cell<unsigned>(world, 0)) {
            holder = reinterpret_cast<void*>(
                reinterpret_cast<unsigned>(Cell<void*>(world, 0xc)) + offset);
        } else {
            holder = Cell<void*>(reinterpret_cast<void*>(spilled), 0);
        }
        ConsiderBuffer(Cell<void*>(holder, 0x10), second);
        spilled += 4u;
        offset += 0x14u;
    }

    const unsigned firstBytes = HeldBytes(first);
    Cell<unsigned>(this, 0x30) = firstBytes;
    const unsigned secondBytes = HeldBytes(second);
    AllocateBufferPair(this, firstBytes, secondBytes);

    unsigned widest = 0;
    remaining = Cell<unsigned>(this, 0x20);
    if (remaining != 0) {
        unsigned row = reinterpret_cast<unsigned>(Cell<void*>(this, 0x24)) + 0x1cu;
        // This second count is deliberately independent of the entry gate.
        remaining = Cell<unsigned>(this, 0x20);
        do {
            void* const at = reinterpret_cast<void*>(row);
            if ((Cell<unsigned char>(at, 0xffffffecu) & 1u) == 0) {
                const unsigned width = Cell<unsigned>(at, 0);
                if (widest <= width) widest = width;
            }
            row += 0x40u;
        } while (--remaining != 0);
    }
    void* const block = memory::runtime::Allocate(widest);
    Cell<void*>(this, 0x48) = block;
    return reinterpret_cast<unsigned>(block);
}

unsigned GameplayManager::AllocateRuntimeLookup() {
    const unsigned initialCount = Cell<unsigned>(this, 0x20);
    Cell<unsigned>(this, 0x64) = 0;
    unsigned largest = 0;
    if (initialCount != 0) {
        unsigned row = reinterpret_cast<unsigned>(Cell<void*>(this, 0x24)) + 0x34u;
        unsigned index = 0;
        for (;;) {
            void* const at = reinterpret_cast<void*>(row);
            const unsigned char flags = Cell<unsigned char>(at, 0xffffffd4u);
            const unsigned bytes = Cell<unsigned>(at, 0);
            if ((flags & 1u) != 0) Cell<unsigned>(this, 0x64) += bytes;
            else if (largest < bytes) largest = bytes;
            const unsigned freshCount = Cell<unsigned>(this, 0x20);
            ++index;
            row += 0x40u;
            if (index >= freshCount) break;
        }
    }
    const unsigned need = Cell<unsigned>(this, 0x64) + largest * 2u;
    const unsigned want = need + (need >> 1);
    Cell<unsigned>(this, 0x64) = need;
    unsigned capacity = 0x100u;
    while (capacity < want) capacity <<= 1;
    const unsigned bytes = capacity * 8u;
    Cell<unsigned>(this, 0x6c) = capacity;
    Cell<unsigned>(this, 0x70) = capacity - 1u;
    void* const table = memory::HeapAlloc(bytes, 0);
    Cell<void*>(this, 0x78) = table;
    FillBlock(table, 0u, bytes);
    return 0;
}

unsigned GameplayManager::ReleaseTransientVaults() {
    unsigned count = Cell<unsigned>(this, 0x20);
    unsigned index = 0;
    unsigned offset = 0;
    if (count != 0) {
        for (;;) {
            void* const record = reinterpret_cast<void*>(
                reinterpret_cast<unsigned>(Cell<void*>(this, 0x24)) + offset);
            if ((Cell<unsigned char>(record, 8) & 1u) == 0)
                static_cast<GameplayVault*>(record)->Unload();
            count = Cell<unsigned>(this, 0x20);
            ++index;
            offset += 0x40u;
            if (index >= count) break;
        }
    }
    return CloseTransientPool(this);
}

unsigned GameplayManager::PrepareRuntimeStorage() {
    AllocateRuntimeBuffers();
    AllocateRuntimeLookup();
    ReleaseTransientVaults();
    const unsigned triple = Cell<unsigned>(this, 0x64) * 3u;
    // Retail 453fd0 is the twelve-byte index-entry stride, not a page count.
    Class::AdoptCollectionStorage(
        Cell<Class*>(this, 0x54), nullptr, sizeof(IndexEntry) * triple);
    return ReleaseLoadingTables(this);
}
}  // namespace nfs::attrib
