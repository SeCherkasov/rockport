#pragma once

#include <cstddef>

namespace nfs::sim {
struct InterfaceRegistryEntries;

struct __attribute__((may_alias)) InterfaceRecord {
    unsigned key;
    void* value;
};

// Observed registry prefix. The allocator word is left intact by Initialize.
struct __attribute__((may_alias)) InterfaceRegistry {
    unsigned unknownAllocator;
    InterfaceRecord* volatile first;
    InterfaceRecord* volatile last;
    InterfaceRecord* volatile end;

    static InterfaceRegistry* Initialize(void* storage, unsigned capacity);
    void Reserve(unsigned capacity);
    void Release();
    void* Find(unsigned key) const;
    void* Insert(unsigned key, const void* value);
    void* Remove(const void* value);

private:
    friend struct InterfaceRegistryEntries;
    struct Construction;
    struct Reservation;
    static InterfaceRegistry* InitializeArgument(void* storage,
                                                const unsigned& capacity);
    void ReserveArgument(const unsigned& capacity);
    void* FindArgument(unsigned& key) const;
    void* InsertArguments(unsigned& key, const void* const& value);
    void* RemoveArgument(const void*& value);
    static void ConstructStorage(void* payload);
    static void ReleaseConstruction(void* payload);
    static void ReserveStorage(void* payload);
    static void ReleaseReservation(void* payload);
};
static_assert(sizeof(InterfaceRecord) == 8);
static_assert(offsetof(InterfaceRecord, value) == 4);
static_assert(sizeof(InterfaceRegistry) == 16);
static_assert(offsetof(InterfaceRegistry, first) == 4);
static_assert(offsetof(InterfaceRegistry, last) == 8);
static_assert(offsetof(InterfaceRegistry, end) == 12);
}  // namespace nfs::sim
