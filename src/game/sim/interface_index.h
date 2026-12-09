#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::sim {

typedef unsigned InterfaceIndexWord __attribute__((may_alias));

struct InterfaceIndex;
struct InterfaceIndexEntries;
struct InterfaceIndexProviderEntries;
struct InterfaceIndexVisitEntries;

// Allocation belongs to the installed policy, not to this borrowed header.
struct __attribute__((may_alias)) InterfaceIndexPolicy {
    void* unknown00;
    using Allocate = unsigned* NFS_THISCALL(InterfaceIndex*, unsigned, unsigned);
    Allocate* volatile allocate;
    using Free = void NFS_THISCALL(InterfaceIndex*, unsigned*, unsigned);
    Free* volatile free;
    using Grow = unsigned NFS_THISCALL(InterfaceIndex*, unsigned);
    Grow* volatile grow;
    void* unknown10;
    using Prepare = void NFS_THISCALL(InterfaceIndex*, unsigned);
    Prepare* volatile prepare;
};

struct __attribute__((may_alias)) InterfaceIndex {
    InterfaceIndexPolicy* volatile policy;
    unsigned* volatile words;
    unsigned volatile capacity;
    unsigned volatile count;

    using Visitor = void(void*);
    // Keep the original range when callbacks change the registered index.
    Visitor* VisitSnapshot(Visitor* visitor) const;
    unsigned NoMatchingRecord(const void* key) const;
    static InterfaceIndex& Registered(unsigned index);
    // The four entity-interface indices share the native 0x30-byte slot stride.
    static InterfaceIndex* EntityInterfaceSlot(unsigned index);
    static InterfaceIndex& EntityInterfaces(unsigned index);
    static void InitializeEntityInterfaces();
    static void DestroyEntityInterfaces();
    // Lifetime of four native-stride slots; only each header is initialized.
    static void* ConstructEntitySlots(void* storage);
    static void DestroyEntitySlots(void* storage);
    void InitializeEntityHeader();
    // The registered-interface indices occupy three native-stride slots.
    static void InitializeRegisteredInterfaces();
    static void DestroyRegisteredInterfaces();
    static void* ConstructRegisteredSlots(void* storage);
    static void DestroyRegisteredSlots(void* storage);
    void InitializeRegisteredHeader();
    void* FindProvider(unsigned key) const;
    void Reserve(unsigned requested);
    // The word is captured before growth, as in the inlined registrations.
    unsigned Append(unsigned value);
    unsigned* Remove(unsigned value);
    unsigned* Erase(unsigned* first, unsigned* last);
    // Headers occupy the first sixteen bytes of each 0x30-byte index slot.
    static InterfaceIndex& At(void* storage, unsigned index);

private:
    friend struct InterfaceIndexEntries;
    friend struct InterfaceIndexProviderEntries;
    friend struct InterfaceIndexVisitEntries;
    unsigned NoMatchingRecordArgument(const volatile InterfaceIndexWord& key) const;
    void* FindProviderArgument(const unsigned& key) const;
    void EnsureRoom();
    void ReserveArgument(unsigned& requested);
    unsigned AppendArgument(const unsigned* const& value);
    unsigned* RemoveArguments(unsigned& value, unsigned& tail, unsigned* registers);
    unsigned* EraseArguments(unsigned& first, unsigned& last, unsigned* registers);
};

static_assert(sizeof(InterfaceIndex) == 16);
static_assert(offsetof(InterfaceIndex, words) == 4);
static_assert(offsetof(InterfaceIndex, capacity) == 8);
static_assert(offsetof(InterfaceIndex, count) == 12);
static_assert(sizeof(InterfaceIndexPolicy) == 24);
static_assert(offsetof(InterfaceIndexPolicy, allocate) == 4);
static_assert(offsetof(InterfaceIndexPolicy, free) == 8);
static_assert(offsetof(InterfaceIndexPolicy, grow) == 12);
static_assert(offsetof(InterfaceIndexPolicy, prepare) == 20);

}  // namespace nfs::sim
