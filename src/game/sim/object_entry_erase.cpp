#include "game/sim/object_lists.h"
#include "core/hook.h"

namespace nfs::sim {
namespace {
using Word = unsigned __attribute__((may_alias));

unsigned ReadWord(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void WriteWord(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
// Native iterators use wrapping SUB followed by arithmetic SAR 3.
unsigned EntryDistance(unsigned bytes) {
    return (bytes >> 3u) | ((bytes & 0x80000000u) != 0u ? 0xe0000000u : 0u);
}
}  // namespace

ObjectEntry* ObjectEntryList::Erase(ObjectEntry* first, ObjectEntry* last) {
    unsigned firstCell = reinterpret_cast<unsigned>(first);
    unsigned lastCell = reinterpret_cast<unsigned>(last);
    unsigned registers[2] = {reinterpret_cast<unsigned>(this), 0u};
    return EraseArguments(firstCell, lastCell, registers);
}

ObjectEntry* ObjectEntryList::EraseArguments(unsigned& first, unsigned& last,
                                             unsigned* registers) {
    auto& firstCell = static_cast<volatile unsigned&>(first);
    auto& lastCell = static_cast<volatile unsigned&>(last);
    const unsigned begin = firstCell;
    const unsigned end = lastCell;
    if (begin == end) return reinterpret_cast<ObjectEntry*>(begin);

    unsigned erased = EntryDistance(end - begin);
    auto& fields = *static_cast<volatile ObjectEntryList*>(this);
    const unsigned initialCount = fields.count;
    const unsigned allocation = reinterpret_cast<unsigned>(fields.entries);
    const unsigned index = EntryDistance(begin - allocation);
    // The original uses both caller argument cells as live scratch words.
    lastCell = erased;
    if (initialCount - erased - index != 0u) {
        unsigned offset = index * sizeof(ObjectEntry);
        firstCell = offset;
        unsigned copied = 0u;
        do {
            const unsigned base = reinterpret_cast<unsigned>(fields.entries);
            const unsigned destination = base + offset;
            if (destination != 0u) {
                const unsigned source = base + (erased + copied + index) * sizeof(ObjectEntry);
                const unsigned object = ReadWord(source);
                WriteWord(destination, object);
                const unsigned active = ReadWord(source + 4u);
                // Reload erased between the two payload stores, even if the
                // first store aliases the physical second argument cell.
                erased = lastCell;
                WriteWord(destination + 4u, active);
            }
            const unsigned liveCount = fields.count;
            const unsigned scratch = firstCell;
            ++copied;
            offset = scratch + sizeof(ObjectEntry);
            firstCell = offset;
            if (copied >= liveCount - erased - index) break;
        } while (true);
    }
    const unsigned updated = fields.count - erased;
    fields.count = updated;
    const unsigned liveBase = reinterpret_cast<unsigned>(fields.entries);
    if (index < updated) {
        registers[0] = liveBase;
        registers[1] = index;
        return reinterpret_cast<ObjectEntry*>(liveBase + index * sizeof(ObjectEntry));
    }
    registers[1] = liveBase;
    return reinterpret_cast<ObjectEntry*>(liveBase + updated * sizeof(ObjectEntry));
}

struct ObjectEntryEraseEntry {
    static ObjectEntry* Invoke(ObjectEntryList* list, unsigned& first, unsigned& last,
                                unsigned* registers) {
        return list->EraseArguments(first, last, registers);
    }
};

// Borrow the real E+4/E+8 cells; ordinary C++ callers use Erase's own cells.
__attribute__((naked)) ObjectEntry* NFS_THISCALL EraseObjectEntries(
    ObjectEntryList*, ObjectEntry*, ObjectEntry*) {
    asm volatile("sub $8,%%esp\n\tmov %%ecx,(%%esp)\n\tmov %%edx,4(%%esp)\n\t"
                 "mov %%esp,%%eax\n\tlea 12(%%esp),%%edx\n\tpush %%eax\n\t"
                 "lea 4(%%edx),%%eax\n\tpush %%eax\n\tpush %%edx\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 16(%%esp),%%esp\n\tpop %%ecx\n\tpop %%edx\n\tret $8"
                 :: "i"(&ObjectEntryEraseEntry::Invoke));
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006755b0, nfs::sim::EraseObjectEntries);
NFS_DIAGNOSTIC_CODE(0x006755b0, nfs::sim::EraseObjectEntries);
NFS_BIND_CODE(0x006ef8c0, nfs::sim::EraseObjectEntries);
NFS_DIAGNOSTIC_CODE(0x006ef8c0, nfs::sim::EraseObjectEntries);
NFS_BIND_CODE(0x006ef9d0, nfs::sim::EraseObjectEntries);
NFS_DIAGNOSTIC_CODE(0x006ef9d0, nfs::sim::EraseObjectEntries);
NFS_BIND_CODE(0x006efae0, nfs::sim::EraseObjectEntries);
NFS_DIAGNOSTIC_CODE(0x006efae0, nfs::sim::EraseObjectEntries);
