#include "game/sim/interface_index_storage.h"
#include "game/sim/interface_index.h"

#include "core/hook.h"

namespace nfs::sim {
namespace {
struct __attribute__((may_alias)) ProviderRecord {
    unsigned char unknown00[8];
    unsigned volatile key;
};
struct __attribute__((may_alias)) IndexedProvider {
    struct __attribute__((may_alias)) Table {
        void* unknown00[3];
        using Record = ProviderRecord* NFS_THISCALL(IndexedProvider*);
        Record* volatile record;
    };
    Table* volatile table;
};
static_assert(offsetof(ProviderRecord, key) == 8);
static_assert(offsetof(IndexedProvider::Table, record) == 0xc);
}

InterfaceIndex* InterfaceIndex::EntityInterfaceSlot(unsigned index) {
    const unsigned address = EntityInterfaceIndices::Address(index * kInterfaceIndexStride);
    return reinterpret_cast<InterfaceIndex*>(address);
}

InterfaceIndex& InterfaceIndex::EntityInterfaces(unsigned index) {
    return *EntityInterfaceSlot(index);
}

void* InterfaceIndex::FindProvider(unsigned key) const {
    return FindProviderArgument(key);
}

void* InterfaceIndex::FindProviderArgument(const unsigned& key) const {
    // The empty case does not consume the physical caller's key cell.
    const unsigned initialCount = count;
    unsigned current = reinterpret_cast<unsigned>(words);
    if (current == current + initialCount * 4u) return nullptr;
    const unsigned wanted = static_cast<const volatile unsigned&>(key);
    do {
        auto* const provider = reinterpret_cast<IndexedProvider*>(
            *reinterpret_cast<const volatile InterfaceIndexWord*>(current));
        if (provider->table->record(provider) != nullptr) {
            // The first callback can replace its table or change the record.
            ProviderRecord* const record = provider->table->record(provider);
            if (record->key == wanted) return provider;
        }
        const unsigned first = reinterpret_cast<unsigned>(words);
        const unsigned used = count;
        current += 4u;
        if (current == first + used * 4u) return nullptr;
    } while (true);
}

struct InterfaceIndexProviderEntries {
    __attribute__((noipa)) static void* Find(const unsigned& key) {
        return InterfaceIndex::EntityInterfaces(0u).FindProviderArgument(key);
    }
};

// Cdecl one word; keep the key in its actual input cell until the range is read.
__attribute__((naked)) void* FindEntityProvider(unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&InterfaceIndexProviderEntries::Find));
}

InterfaceIndex* EntityInterfaceIndex(unsigned index) {
    return InterfaceIndex::EntityInterfaceSlot(index);
}

unsigned EntityInterfaceCount(unsigned index) {
    // The unchecked native accessor adds the field offset after 32-bit wrap,
    // even when the selected slot address itself wraps to zero.
    const unsigned address = reinterpret_cast<unsigned>(
        InterfaceIndex::EntityInterfaceSlot(index)) + offsetof(InterfaceIndex, count);
    return *reinterpret_cast<const volatile InterfaceIndexWord*>(address);
}
}

NFS_BIND_CODE(0x006ed450, nfs::sim::FindEntityProvider);
NFS_DIAGNOSTIC_CODE(0x006ed450, nfs::sim::FindEntityProvider);
NFS_BIND_CODE(0x006eab60, nfs::sim::EntityInterfaceIndex);
NFS_DIAGNOSTIC_CODE(0x006eab60, nfs::sim::EntityInterfaceIndex);
NFS_BIND_CODE(0x006eb870, nfs::sim::EntityInterfaceCount);
NFS_DIAGNOSTIC_CODE(0x006eb870, nfs::sim::EntityInterfaceCount);
