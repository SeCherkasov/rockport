#include "game/sim/interface_index_storage.h"
#include "game/sim/interface_index.h"

#include "core/hook.h"

namespace nfs::sim {
namespace {
using Visitor = InterfaceIndex::Visitor;

Visitor* VisitRange(unsigned first, unsigned used, Visitor* const& visitor) {
    const unsigned last = first + (used << 2);
    // Native loads the physical callback cell only after the range header,
    // then holds that callback even if it changes the caller's cell.
    Visitor* const action = static_cast<Visitor* const volatile&>(visitor);
    for (unsigned current = first; current != last; current += 4u) {
        const unsigned value =
            *reinterpret_cast<const volatile InterfaceIndexWord*>(current);
        action(reinterpret_cast<void*>(value));
    }
    return action;
}

// Only the identity word and record callback of these borrowed prefixes are known.
struct __attribute__((may_alias)) RegisteredIdentityRecord {
    unsigned unk_00;
    unsigned volatile identity;
};
struct __attribute__((may_alias)) RegisteredRecordObject {
    struct __attribute__((may_alias)) Table {
        void* unk_00;
        using Read = RegisteredIdentityRecord* NFS_THISCALL(RegisteredRecordObject*);
        Read* volatile record;
    };
    Table* volatile table;
};
static_assert(offsetof(RegisteredIdentityRecord, identity) == 4u);
static_assert(offsetof(RegisteredRecordObject::Table, record) == 4u);
static_assert(offsetof(RegisteredRecordObject, table) == 0u);

bool MatchesRegisteredIdentity(unsigned word, const RegisteredIdentityRecord* key) {
    auto* const object = reinterpret_cast<RegisteredRecordObject*>(word);
    const auto* const record = object->table->record(object);
    if (record == nullptr) return key == nullptr;
    if (key == nullptr) return false;
    // The callback can change either identity; record is read before key.
    const unsigned identity = record->identity;
    __asm__ volatile("" : : : "memory");
    return identity == key->identity;
}
}  // namespace

InterfaceIndex& InterfaceIndex::Registered(unsigned index) {
    return At(reinterpret_cast<void*>(RegisteredInterfaceIndices::Address()), index);
}

InterfaceIndex::Visitor* InterfaceIndex::VisitSnapshot(Visitor* visitor) const {
    const unsigned first = reinterpret_cast<unsigned>(words);
    const unsigned used = count;
    return VisitRange(first, used, visitor);
}

unsigned InterfaceIndex::NoMatchingRecord(const void* key) const {
    const unsigned word = reinterpret_cast<unsigned>(key);
    return NoMatchingRecordArgument(word);
}

unsigned InterfaceIndex::NoMatchingRecordArgument(
        const volatile InterfaceIndexWord& key) const {
    const unsigned initialCount = count;
    unsigned cursor = reinterpret_cast<unsigned>(words);
    if (cursor == cursor + initialCount * 4u) return 1u;

    // Empty ranges do not read the caller's cell. A nonempty walk holds its
    // pointer before the first callback, but reads its identity after each one.
    const auto* const capturedKey = reinterpret_cast<const RegisteredIdentityRecord*>(key);
    do {
        const unsigned object =
            *reinterpret_cast<const volatile InterfaceIndexWord*>(cursor);
        if (MatchesRegisteredIdentity(object, capturedKey)) return 0u;
        const unsigned data = reinterpret_cast<unsigned>(words);
        const unsigned used = count;
        cursor += 4u;
        if (cursor == data + used * 4u) return 1u;
    } while (true);
}

struct InterfaceIndexVisitEntries {
    __attribute__((used, noinline)) static unsigned NoMatch(
            const volatile InterfaceIndexWord& key) {
        return InterfaceIndex::Registered(0u).NoMatchingRecordArgument(key);
    }

    static Visitor* Indexed(const unsigned& index, Visitor* const& visitor) {
        const unsigned selected = static_cast<const volatile unsigned&>(index);
        const auto& target = InterfaceIndex::Registered(selected);
        const unsigned first = reinterpret_cast<unsigned>(target.words);
        const unsigned used = target.count;
        return VisitRange(first, used, visitor);
    }

    static Visitor* Fourth(Visitor* const& visitor) {
        const auto& target = InterfaceIndex::Registered(4u);
        // The fixed-index copy reads count before the allocation pointer.
        const unsigned used = target.count;
        const unsigned first = reinterpret_cast<unsigned>(target.words);
        return VisitRange(first, used, visitor);
    }
};

__attribute__((naked)) Visitor* VisitRegisteredIndex(unsigned, Visitor*) {
    asm volatile("lea 4(%%esp),%%eax\n\tlea 4(%%eax),%%edx\n\t"
                 "push %%edx\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret"
                 :: "i"(&InterfaceIndexVisitEntries::Indexed));
}

__attribute__((naked)) Visitor* VisitRegisteredIndex4(Visitor*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret"
                 :: "i"(&InterfaceIndexVisitEntries::Fourth));
}

// Both native copies ignore ECX and the second word, retaining the actual key cell.
__attribute__((naked, noinline)) unsigned NFS_THISCALL NoMatchingRegisteredRecord(
        void*, const void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tcall %P0\n\t"
                 "lea 4(%%esp),%%esp\n\tret $8"
                 :: "i"(&InterfaceIndexVisitEntries::NoMatch) : "memory");
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f0040, nfs::sim::VisitRegisteredIndex);
NFS_DIAGNOSTIC_CODE(0x006f0040, nfs::sim::VisitRegisteredIndex);
NFS_BIND_CODE(0x006f0000, nfs::sim::VisitRegisteredIndex4);
NFS_DIAGNOSTIC_CODE(0x006f0000, nfs::sim::VisitRegisteredIndex4);
NFS_BIND_CODE(0x006eed60, nfs::sim::NoMatchingRegisteredRecord);
NFS_DIAGNOSTIC_CODE(0x006eed60, nfs::sim::NoMatchingRegisteredRecord);
NFS_BIND_CODE(0x006ef260, nfs::sim::NoMatchingRegisteredRecord);
NFS_DIAGNOSTIC_CODE(0x006ef260, nfs::sim::NoMatchingRegisteredRecord);
