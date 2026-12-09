#include "game/memory/routing/item_owner_lifetime.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
namespace {
using Word = unsigned __attribute__((may_alias, aligned(1)));
unsigned ReadWord(unsigned address) {
    const unsigned value = *reinterpret_cast<const volatile Word*>(address);
    asm volatile("" : : : "memory");
    return value;
}
unsigned char ReadByte(unsigned address) {
    const unsigned char value = *reinterpret_cast<const volatile unsigned char*>(address);
    asm volatile("" : : : "memory");
    return value;
}
void StoreWord(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
}  // namespace

unsigned long long MemoryItemOwnerLifetime::Retire(MemoryItemOwner* owner,
    unsigned incomingEdx) {
    const unsigned address = reinterpret_cast<unsigned>(owner);
    StoreWord(address, NFS_AT(rdata_00894264, 0x10));
    unsigned cursor = address + 0x10u;
    unsigned edx = incomingEdx;
    // Native reads the first name byte separately; only subsequent reads
    // replace DL. Keep both the read sequence and its full physical reply.
    if (cursor != 0u && ReadByte(cursor) != 0u) {
        unsigned char byte;
        do {
            byte = ReadByte(cursor + 1u);
            cursor += 1u;
            edx = (edx & 0xffffff00u) | byte;
        } while (byte != 0u);
    }
    StoreWord(address, NFS_AT(rdata_00894264));
    const unsigned next = ReadWord(address + offsetof(MemoryItemOwner, nextLink));
    const unsigned previous = ReadWord(address + offsetof(MemoryItemOwner, previousLink));
    StoreWord(previous, next);
    StoreWord(next + 4u, previous);
    return (static_cast<unsigned long long>(edx) << 32u) | next;
}
}  // namespace nfs::memory
