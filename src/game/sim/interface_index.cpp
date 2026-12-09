#include "game/sim/interface_index.h"
#include "core/hook.h"

namespace nfs::sim {

void InterfaceIndex::Reserve(unsigned requested) {
    ReserveArgument(requested);
}

void InterfaceIndex::ReserveArgument(unsigned& requested) {
    auto& incoming = static_cast<volatile unsigned&>(requested);
    const unsigned available = capacity;
    const unsigned wanted = incoming;
    if (wanted <= available) return;

    InterfaceIndexPolicy* const preparation = policy;
    preparation->prepare(this, wanted);
    const unsigned oldCapacity = capacity;
    InterfaceIndexPolicy* const allocationPolicy = policy;
    unsigned* const oldWords = words;
    const unsigned oldCount = count;
    // The physical caller's capacity cell becomes scratch before Allocate;
    // Free later reads that same cell after all element-copy callbacks.
    incoming = oldCapacity;
    unsigned* const allocation = allocationPolicy->allocate(this, wanted, 0x10u);
    words = allocation;
    capacity = wanted;
    if (oldWords == allocation) return;

    count = 0u;
    if (static_cast<int>(oldCount) > 0) {
        unsigned source = reinterpret_cast<unsigned>(oldWords);
        unsigned remaining = oldCount;
        do {
            const unsigned* const word = reinterpret_cast<const unsigned*>(source);
            AppendArgument(word);
            source += 4u;
        } while (--remaining != 0u);
    }
    if (oldWords != nullptr) {
        const unsigned releaseCapacity = incoming;
        InterfaceIndexPolicy* const releasePolicy = policy;
        releasePolicy->free(this, oldWords, releaseCapacity);
    }
}

void InterfaceIndex::EnsureRoom() {
    const unsigned used = count;
    const unsigned room = capacity;
    if (used >= room) {
        InterfaceIndexPolicy* const growthPolicy = policy;
        const unsigned wanted = growthPolicy->grow(this, used + 1u);
        Reserve(wanted);
    }
}

unsigned InterfaceIndex::Append(unsigned value) {
    EnsureRoom();
    // Registration holds the value across callbacks and loads count before
    // allocation, unlike some constructor-inlined publication sequences.
    const unsigned current = count;
    unsigned* const allocation = words;
    const unsigned slot = reinterpret_cast<unsigned>(allocation) + current * 4u;
    if (slot != 0u) *reinterpret_cast<volatile InterfaceIndexWord*>(slot) = value;
    const unsigned updated = count + 1u;
    count = updated;
    return updated;
}

unsigned InterfaceIndex::AppendArgument(const unsigned* const& value) {
    EnsureRoom();
    const unsigned current = count;
    unsigned* const allocation = words;
    const unsigned slot = reinterpret_cast<unsigned>(allocation) + current * 4u;
    if (slot != 0u) {
        // A null destination skips even the original input pointer-cell load.
        const unsigned* const source =
            *static_cast<const unsigned* const volatile*>(&value);
        const unsigned word = *reinterpret_cast<const volatile InterfaceIndexWord*>(source);
        *reinterpret_cast<volatile InterfaceIndexWord*>(slot) = word;
    }
    count = count + 1u;
    return slot;
}


namespace {
// Native pointer differences are 32-bit SUB followed by arithmetic SAR 2.
unsigned WordDistance(unsigned bytes) {
    return (bytes >> 2u) | ((bytes & 0x80000000u) != 0u ? 0xc0000000u : 0u);
}
unsigned ReadIndexWord(unsigned address) {
    return *reinterpret_cast<const volatile InterfaceIndexWord*>(address);
}
void WriteIndexWord(unsigned address, unsigned value) {
    *reinterpret_cast<volatile InterfaceIndexWord*>(address) = value;
}
}  // namespace

InterfaceIndex& InterfaceIndex::At(void* storage, unsigned index) {
    const unsigned slot = reinterpret_cast<unsigned>(storage) + index * 0x30u;
    return *reinterpret_cast<InterfaceIndex*>(slot);
}

unsigned* InterfaceIndex::Remove(unsigned value) {
    unsigned tail = 0u;
    unsigned registers[2] = {reinterpret_cast<unsigned>(this), 0u};
    return RemoveArguments(value, tail, registers);
}

unsigned* InterfaceIndex::RemoveArguments(unsigned& value, unsigned& tail,
                                           unsigned* registers) {
    auto& incomingValue = static_cast<volatile unsigned&>(value);
    auto& incomingTail = static_cast<volatile unsigned&>(tail);
    const unsigned first = reinterpret_cast<unsigned>(words);
    const unsigned used = count;
    const unsigned last = first + used * 4u;
    unsigned out = first;
    if (first != last) {
        // Empty ranges do not read the original value cell at all.
        const unsigned sought = incomingValue;
        while (ReadIndexWord(out) != sought) {
            out += 4u;
            if (out == last) break;
        }
        if (out != last) {
            unsigned source = out + 4u;
            while (source != last) {
                const unsigned element = ReadIndexWord(source);
                if (element != sought) {
                    WriteIndexWord(out, element);
                    out += 4u;
                }
                source += 4u;
            }
        }
    }
    const unsigned freshFirst = reinterpret_cast<unsigned>(words);
    const unsigned freshCount = count;
    const unsigned end = freshFirst + freshCount * 4u;
    registers[0] = reinterpret_cast<unsigned>(this);
    registers[1] = end;
    if (out == end) return reinterpret_cast<unsigned*>(out);

    // Native writes E+8 before E+4, then tail-jumps with those same cells.
    incomingTail = end;
    incomingValue = out;
    return EraseArguments(value, tail, registers);
}

unsigned* InterfaceIndex::Erase(unsigned* first, unsigned* last) {
    unsigned firstCell = reinterpret_cast<unsigned>(first);
    unsigned lastCell = reinterpret_cast<unsigned>(last);
    unsigned registers[2] = {reinterpret_cast<unsigned>(this), 0u};
    return EraseArguments(firstCell, lastCell, registers);
}

unsigned* InterfaceIndex::EraseArguments(unsigned& firstCell, unsigned& lastCell,
                                          unsigned* registers) {
    auto& incomingFirst = static_cast<volatile unsigned&>(firstCell);
    auto& incomingLast = static_cast<volatile unsigned&>(lastCell);
    const unsigned first = incomingFirst;
    const unsigned last = incomingLast;
    if (first == last) return reinterpret_cast<unsigned*>(first);

    const unsigned allocation = reinterpret_cast<unsigned>(words);
    const unsigned erased = WordDistance(last - first);
    const unsigned initialCount = count;
    const unsigned index = WordDistance(first - allocation);
    if (initialCount - erased - index != 0u) {
        unsigned offset = index * 4u;
        incomingFirst = offset;
        unsigned copied = 0u;
        unsigned remaining;
        do {
            const unsigned liveWords = reinterpret_cast<unsigned>(words);
            const unsigned destination = offset + liveWords;
            if (destination != 0u) {
                const unsigned source = liveWords + (copied + erased + index) * 4u;
                const unsigned word = ReadIndexWord(source);
                WriteIndexWord(destination, word);
            }
            // A destination may alias count or the original scratch cell.
            const unsigned liveCount = count;
            const unsigned scratch = incomingFirst;
            ++copied;
            offset = scratch + 4u;
            remaining = liveCount - erased - index;
            incomingFirst = offset;
        } while (copied < remaining);
    }
    const unsigned updated = count - erased;
    count = updated;
    registers[1] = index;
    const unsigned liveWords = reinterpret_cast<unsigned>(words);
    if (index < updated) {
        return reinterpret_cast<unsigned*>(liveWords + index * 4u);
    }
    // The native clamped-return branch also leaves the allocation in ECX.
    registers[0] = liveWords;
    return reinterpret_cast<unsigned*>(liveWords + updated * 4u);
}

struct InterfaceIndexEntries {
    static void Reserve(InterfaceIndex* index, unsigned& requested) {
        index->ReserveArgument(requested);
    }
    static unsigned Append(InterfaceIndex* index, const unsigned* const& value) {
        return index->AppendArgument(value);
    }
    static unsigned* RemoveIndexed(void* storage, unsigned& value, unsigned& index,
                                   unsigned* registers) {
        const unsigned selected = static_cast<volatile unsigned&>(index);
        auto& target = InterfaceIndex::At(storage, selected);
        return target.RemoveArguments(value, index, registers);
    }
    static unsigned* Erase(InterfaceIndex* index, unsigned& first, unsigned& last,
                           unsigned* registers) {
        return index->EraseArguments(first, last, registers);
    }
};

}  // namespace nfs::sim

// Keep the externally referenced specialization names at the physical ABI
// boundary. Both policies share the native four-byte algorithm above.
namespace nfs::array {
struct Array;
struct Reserve_674510;
struct Reserve_674580;
struct Add_674e90;
struct Add_674f10;
template<class T> void NFS_THISCALL Reserve(Array*, unsigned);
template<class T> void NFS_THISCALL Add(Array*, const unsigned*);

#define NFS_INTERFACE_INDEX_RESERVE(Policy) \
    template<> __attribute__((naked)) \
    void NFS_THISCALL Reserve<Policy>(Array*, unsigned) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t" \
                     "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4" \
                     :: "i"(&sim::InterfaceIndexEntries::Reserve)); \
    }
NFS_INTERFACE_INDEX_RESERVE(Reserve_674510)
NFS_INTERFACE_INDEX_RESERVE(Reserve_674580)
#undef NFS_INTERFACE_INDEX_RESERVE

#define NFS_INTERFACE_INDEX_APPEND(Policy) \
    template<> __attribute__((naked)) \
    void NFS_THISCALL Add<Policy>(Array*, const unsigned*) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t" \
                     "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4" \
                     :: "i"(&sim::InterfaceIndexEntries::Append)); \
    }
NFS_INTERFACE_INDEX_APPEND(Add_674e90)
NFS_INTERFACE_INDEX_APPEND(Add_674f10)
#undef NFS_INTERFACE_INDEX_APPEND
}  // namespace nfs::array

NFS_BIND_CODE(0x00674510, nfs::array::Reserve<nfs::array::Reserve_674510>);
NFS_DIAGNOSTIC_CODE(0x00674510, nfs::array::Reserve<nfs::array::Reserve_674510>);
NFS_BIND_CODE(0x00674580, nfs::array::Reserve<nfs::array::Reserve_674580>);
NFS_DIAGNOSTIC_CODE(0x00674580, nfs::array::Reserve<nfs::array::Reserve_674580>);
NFS_BIND_CODE(0x00674e90, nfs::array::Add<nfs::array::Add_674e90>);
NFS_DIAGNOSTIC_CODE(0x00674e90, nfs::array::Add<nfs::array::Add_674e90>);
NFS_BIND_CODE(0x00674f10, nfs::array::Add<nfs::array::Add_674f10>);
NFS_DIAGNOSTIC_CODE(0x00674f10, nfs::array::Add<nfs::array::Add_674f10>);

namespace nfs::sim {
__attribute__((naked)) unsigned* NFS_THISCALL EraseInterfaceIndex(
    InterfaceIndex*, unsigned*, unsigned*) {
    asm volatile("sub $8,%%esp\n\tmov %%ecx,(%%esp)\n\tmov %%edx,4(%%esp)\n\t"
                 "mov %%esp,%%eax\n\tlea 12(%%esp),%%edx\n\tpush %%eax\n\t"
                 "lea 4(%%edx),%%eax\n\tpush %%eax\n\tpush %%edx\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 16(%%esp),%%esp\n\tpop %%ecx\n\tpop %%edx\n\tret $8"
                 :: "i"(&InterfaceIndexEntries::Erase));
}
}  // namespace nfs::sim

namespace nfs::array {
template<unsigned Stride>
unsigned* NFS_THISCALL RemoveIndexed(void*, unsigned, unsigned);
template<> __attribute__((naked))
unsigned* NFS_THISCALL RemoveIndexed<0x30u>(void*, unsigned, unsigned) {
    asm volatile("sub $8,%%esp\n\tmov %%ecx,(%%esp)\n\tmov %%edx,4(%%esp)\n\t"
                 "mov %%esp,%%eax\n\tlea 12(%%esp),%%edx\n\tpush %%eax\n\t"
                 "lea 4(%%edx),%%eax\n\tpush %%eax\n\tpush %%edx\n\tpush %%ecx\n\t"
                 "call %P0\n\tlea 16(%%esp),%%esp\n\tpop %%ecx\n\tpop %%edx\n\tret $8"
                 :: "i"(&sim::InterfaceIndexEntries::RemoveIndexed));
}
}  // namespace nfs::array

NFS_BIND_CODE(0x006f41e0, nfs::array::RemoveIndexed<0x30u>);
NFS_DIAGNOSTIC_CODE(0x006f41e0, nfs::array::RemoveIndexed<0x30u>);
NFS_BIND_CODE(0x006f4260, nfs::array::RemoveIndexed<0x30u>);
NFS_DIAGNOSTIC_CODE(0x006f4260, nfs::array::RemoveIndexed<0x30u>);
NFS_BIND_CODE(0x006f0730, nfs::sim::EraseInterfaceIndex);
NFS_DIAGNOSTIC_CODE(0x006f0730, nfs::sim::EraseInterfaceIndex);
NFS_BIND_CODE(0x006f07c0, nfs::sim::EraseInterfaceIndex);
NFS_DIAGNOSTIC_CODE(0x006f07c0, nfs::sim::EraseInterfaceIndex);
