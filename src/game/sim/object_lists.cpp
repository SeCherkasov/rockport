#include "game/sim/object_lists.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::array {
struct Array;
struct Reserve_6749e0;
struct Reserve_6ef850;
struct Reserve_6ef960;
struct Reserve_6efa70;
}  // namespace nfs::array

namespace nfs::sim {
namespace detail {
constinit EntityObjectListStorage entityObjectLists{};
}  // namespace detail

namespace {
using Grow = unsigned NFS_THISCALL(ObjectEntryList*, unsigned wanted);
using Free = void NFS_THISCALL(ObjectEntryList*, ObjectEntry*, unsigned capacity);
using Delete = void NFS_THISCALL(void*, unsigned flags);

template<class Storage>
DeferredObjectLists BindStorage(Storage& storage) {
    return {storage.retired, storage.active, storage.total};
}

// The native entry points may receive an instance other than the global list.
template<unsigned ActiveOffset>
DeferredObjectLists BindStorage(void* storage) {
    static_assert(ActiveOffset == offsetof(EntityObjectListStorage, active) ||
                  ActiveOffset == offsetof(VehicleObjectListStorage, active) ||
                  ActiveOffset == offsetof(ActivityObjectListStorage, active) ||
                  ActiveOffset == offsetof(ModelObjectListStorage, active));
    auto* const bytes = static_cast<unsigned char*>(storage);
    return {*reinterpret_cast<ObjectEntryList*>(bytes),
            *reinterpret_cast<ObjectEntryList*>(bytes + ActiveOffset),
            *reinterpret_cast<unsigned*>(bytes + 2u * ActiveOffset)};
}

}  // namespace

void ObjectEntryList::Reserve(unsigned requested) {
    ReserveArgument(requested);
}

void ObjectEntryList::ReserveArgument(unsigned& requested) {
    auto& incoming = static_cast<volatile unsigned&>(requested);
    auto& storage = static_cast<volatile ObjectEntryList&>(*this);
    const unsigned available = storage.capacity;
    const unsigned wanted = incoming;
    if (wanted <= available) return;

    ObjectEntryListPolicy* const preparePolicy = storage.policy;
    preparePolicy->prepare(this, wanted);
    const unsigned oldCapacity = storage.capacity;
    ObjectEntryListPolicy* const allocationPolicy = storage.policy;
    ObjectEntry* const oldEntries = storage.entries;
    const unsigned oldCount = storage.count;
    // The original caller cell becomes the old allocation's capacity before
    // allocation. A callback may alias it, so free reads that same cell later.
    incoming = oldCapacity;
    ObjectEntry* const allocation = allocationPolicy->allocate(this, wanted, 0x10u);
    storage.entries = allocation;
    storage.capacity = wanted;
    if (oldEntries == allocation) return;

    storage.count = 0u;
    if (static_cast<int>(oldCount) > 0) {
        unsigned source = reinterpret_cast<unsigned>(oldEntries);
        unsigned remaining = oldCount;
        do {
            const ObjectEntry* const entry = reinterpret_cast<const ObjectEntry*>(source);
            AppendArgument(entry);
            source += sizeof(ObjectEntry);
        } while (--remaining != 0u);
    }
    if (oldEntries != nullptr) {
        const unsigned releaseCapacity = incoming;
        ObjectEntryListPolicy* const releasePolicy = storage.policy;
        releasePolicy->free(this, oldEntries, releaseCapacity);
    }
}

void ObjectEntryList::Append(const ObjectEntry& entry) {
    const ObjectEntry* const input = &entry;
    AppendArgument(input);
}

unsigned ObjectEntryList::AppendArgument(const ObjectEntry* const& entry) {
    auto& storage = static_cast<volatile ObjectEntryList&>(*this);
    const unsigned used = storage.count;
    const unsigned room = storage.capacity;
    if (used >= room) {
        ObjectEntryListPolicy* const growthPolicy = storage.policy;
        const unsigned wanted = growthPolicy->grow(this, used + 1u);
        Reserve(wanted);
    }
    const unsigned index = storage.count;
    ObjectEntry* const first = storage.entries;
    const unsigned slot = reinterpret_cast<unsigned>(first) + index * sizeof(ObjectEntry);
    if (slot != 0u) {
        // The physical caller's pointer is not read until all growth callbacks
        // finish, and a null destination skips even this pointer-cell read.
        const ObjectEntry* const input =
            *static_cast<const ObjectEntry* const volatile*>(&entry);
        const auto& source = *static_cast<const volatile ObjectEntry*>(input);
        auto& target = *reinterpret_cast<volatile ObjectEntry*>(slot);
        target.objectWord = source.objectWord;
        target.active = source.active;
    }
    storage.count = storage.count + 1u;
    // Native leaves the computed destination in EAX even though its legacy
    // C++ signature is void. The physical bridge retains that raw word.
    return slot;
}

struct ObjectEntryListEntries {
    static void Reserve(ObjectEntryList* storage, unsigned& requested) {
        storage->ReserveArgument(requested);
    }
    static unsigned Append(ObjectEntryList* storage, const ObjectEntry* const& entry) {
        return storage->AppendArgument(entry);
    }
};

void DeferredObjectLists::EnsureCapacity(ObjectEntryList& list) {
    if (list.count >= list.capacity) {
        const unsigned wanted = reinterpret_cast<Grow*>(list.vtable[3])(
            &list, list.count + 1u);
        list.Reserve(wanted);
    }
}

void DeferredObjectLists::Push(ObjectEntryList& list, unsigned objectWord) {
    EnsureCapacity(list);
    ObjectEntry* const slot = list.entries + list.count;
    if (slot != nullptr) {
        slot->objectWord = objectWord;
        slot->active = 1u;
    }
    ++list.count;
}

void DeferredObjectLists::PushCopy(ObjectEntryList& list,
                                 const ObjectEntry& entry) {
    EnsureCapacity(list);
    ObjectEntry* const slot = list.entries + list.count;
    if (slot != nullptr) {
        // Growth does not replace the borrowed source entry with a snapshot.
        slot->objectWord = entry.objectWord;
        slot->active = entry.active;
    }
    ++list.count;
}

void DeferredObjectLists::Register(unsigned objectWord) {
    Push(active_, objectWord);
    ++total_;
}

bool DeferredObjectLists::Retire(unsigned objectWord) {
    ObjectEntry* entry = active_.entries;
    ObjectEntry* const end = entry + active_.count;
    for (; entry != end; ++entry) {
        if (entry->active != 0u && entry->objectWord == objectWord) {
            entry->active = 0u;
            Push(retired_, objectWord);
            return true;
        }
    }
    return false;
}

void DeferredObjectLists::RemoveValue(ObjectEntryList& list,
                                      unsigned objectWord) {
    ObjectEntry* out = list.entries;
    ObjectEntry* const end = out + list.count;
    while (out != end && out->objectWord != objectWord) ++out;
    if (out != end) {
        for (ObjectEntry* entry = out + 1; entry != end; ++entry) {
            if (entry->objectWord != objectWord) {
                out->objectWord = entry->objectWord;
                out->active = entry->active;
                ++out;
            }
        }
    }
    ObjectEntry* const tail = list.entries + list.count;
    if (out != tail) list.Erase(out, tail);
}

void DeferredObjectLists::Remove(unsigned objectWord) {
    RemoveValue(active_, objectWord);
    RemoveValue(retired_, objectWord);
    --total_;
}

void DeferredObjectLists::DropInactive(ObjectEntryList& list) {
    ObjectEntry* out = list.entries;
    ObjectEntry* const end = out + list.count;
    while (out != end && out->active != 0u) ++out;
    if (out != end) {
        for (ObjectEntry* entry = out + 1; entry != end; ++entry) {
            if (entry->active != 0u) {
                out->objectWord = entry->objectWord;
                out->active = entry->active;
                ++out;
            }
        }
    }
    list.Erase(out, end);
}

void DeferredObjectLists::Collect() {
    DropInactive(active_);
    while (retired_.count != 0u) {
        ObjectEntry* const first = retired_.entries;
        void* const object = reinterpret_cast<void*>(first->objectWord);
        retired_.Erase(first, first + 1);
        if (object != nullptr) {
            reinterpret_cast<Delete*>(
                (*reinterpret_cast<void***>(object))[0])(object, 1u);
        }
    }
    // Destructors may have retired further entries in the active list.
    DropInactive(active_);
}

void DeferredObjectLists::Shutdown() {
    Collect();
    ObjectEntry* entry = active_.entries;
    while (entry != active_.entries + active_.count) {
        if (entry->active != 0u) PushCopy(retired_, *entry);
        ++entry;
    }
    if (static_cast<int>(active_.count) > 0) active_.count = 0u;
    if (active_.entries != nullptr) {
        reinterpret_cast<Free*>(active_.vtable[2])(
            &active_, active_.entries, active_.capacity);
        active_.entries = nullptr;
        active_.capacity = 0u;
        active_.count = 0u;
    }
    Collect();
}

void CollectObjectLists() {
    VehicleObjectLists().Collect();
    ActivityObjectLists().Collect();
    ModelObjectLists().Collect();
    EntityObjectLists().Collect();
}

void ShutdownObjectLists() {
    ActivityObjectLists().Shutdown();
    EntityObjectLists().Shutdown();
    VehicleObjectLists().Shutdown();
    ModelObjectLists().Shutdown();
}
DeferredObjectLists VehicleObjectLists() { return BindStorage(VehicleListStorage()); }
DeferredObjectLists ModelObjectLists() { return BindStorage(ModelListStorage()); }
DeferredObjectLists ActivityObjectLists() { return BindStorage(ActivityListStorage()); }
DeferredObjectLists EntityObjectLists() { return BindStorage(EntityListStorage()); }
}  // namespace nfs::sim

// Address registrations remain at the compatibility boundary; algorithms above
// share typed list storage and do not dispatch through original addresses.
namespace nfs::array {
template<class T>
void NFS_THISCALL Reserve(Array*, unsigned);

// Preserve each externally named specialization and its actual argument cell.
#define NFS_OBJECT_ENTRY_RESERVE(Policy) \
    template<> __attribute__((naked)) \
    void NFS_THISCALL Reserve<Policy>(Array*, unsigned) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t" \
                     "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4" \
                     :: "i"(&sim::ObjectEntryListEntries::Reserve)); \
    }
NFS_OBJECT_ENTRY_RESERVE(Reserve_6749e0)
NFS_OBJECT_ENTRY_RESERVE(Reserve_6ef850)
NFS_OBJECT_ENTRY_RESERVE(Reserve_6ef960)
NFS_OBJECT_ENTRY_RESERVE(Reserve_6efa70)
#undef NFS_OBJECT_ENTRY_RESERVE

template<unsigned Inner, class T, unsigned Total>
void NFS_THISCALL AddKey(void* self, unsigned key) {
    static_assert(Total == 2u * Inner);
    sim::BindStorage<Inner>(self).Register(key);
}
template<unsigned Inner, class T>
bool NFS_THISCALL ClaimKey(void* self, unsigned key) {
    return sim::BindStorage<Inner>(self).Retire(key);
}
template<unsigned Inner, unsigned Total, unsigned Erase>
void NFS_THISCALL RemoveKey(void* self, unsigned key) {
    static_assert(Total == 2u * Inner);
    sim::BindStorage<Inner>(self).Remove(key);
}
template<unsigned Inner, unsigned Compact, unsigned Erase>
void NFS_THISCALL CompactLists(void* self) {
    sim::BindStorage<Inner>(self).Collect();
}
template<unsigned Inner, unsigned Compact, unsigned Erase, class T>
void NFS_THISCALL PromoteThenCompact(void* self) {
    sim::BindStorage<Inner>(self).Shutdown();
}
}  // namespace nfs::array

namespace nfs::stl {
template<unsigned ReserveAddress>
void NFS_THISCALL PushBack8(void*, const unsigned*);

// These four legacy names share the observed two-word list storage.
#define NFS_OBJECT_ENTRY_APPEND(ReserveAddress) \
    template<> __attribute__((naked)) \
    void NFS_THISCALL PushBack8<ReserveAddress>(void*, const unsigned*) { \
        asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\t" \
                     "call %P0\n\tlea 8(%%esp),%%esp\n\tret $4" \
                     :: "i"(&sim::ObjectEntryListEntries::Append)); \
    }
NFS_OBJECT_ENTRY_APPEND(0x006749e0u)
NFS_OBJECT_ENTRY_APPEND(0x006ef850u)
NFS_OBJECT_ENTRY_APPEND(0x006ef960u)
NFS_OBJECT_ENTRY_APPEND(0x006efa70u)
#undef NFS_OBJECT_ENTRY_APPEND
}  // namespace nfs::stl

NFS_BIND_CODE(0x00675550, nfs::stl::PushBack8<0x006749e0u>);
NFS_DIAGNOSTIC_CODE(0x00675550, nfs::stl::PushBack8<0x006749e0u>);
NFS_BIND_CODE(0x006f3850, nfs::stl::PushBack8<0x006ef850u>);
NFS_DIAGNOSTIC_CODE(0x006f3850, nfs::stl::PushBack8<0x006ef850u>);
NFS_BIND_CODE(0x006f3960, nfs::stl::PushBack8<0x006ef960u>);
NFS_DIAGNOSTIC_CODE(0x006f3960, nfs::stl::PushBack8<0x006ef960u>);
NFS_BIND_CODE(0x006f3a90, nfs::stl::PushBack8<0x006efa70u>);
NFS_DIAGNOSTIC_CODE(0x006f3a90, nfs::stl::PushBack8<0x006efa70u>);

NFS_BIND_CODE(0x006749e0, nfs::array::Reserve<nfs::array::Reserve_6749e0>);
NFS_DIAGNOSTIC_CODE(0x006749e0, nfs::array::Reserve<nfs::array::Reserve_6749e0>);
NFS_BIND_CODE(0x006ef850, nfs::array::Reserve<nfs::array::Reserve_6ef850>);
NFS_DIAGNOSTIC_CODE(0x006ef850, nfs::array::Reserve<nfs::array::Reserve_6ef850>);
NFS_BIND_CODE(0x006ef960, nfs::array::Reserve<nfs::array::Reserve_6ef960>);
NFS_DIAGNOSTIC_CODE(0x006ef960, nfs::array::Reserve<nfs::array::Reserve_6ef960>);
NFS_BIND_CODE(0x006efa70, nfs::array::Reserve<nfs::array::Reserve_6efa70>);
NFS_DIAGNOSTIC_CODE(0x006efa70, nfs::array::Reserve<nfs::array::Reserve_6efa70>);

NFS_BIND_CODE(0x0067a5e0,
            nfs::array::AddKey<0x510u, nfs::array::Reserve_6749e0, 0xa20u>);
NFS_DIAGNOSTIC_CODE(0x0067a5e0,
            nfs::array::AddKey<0x510u, nfs::array::Reserve_6749e0, 0xa20u>);
NFS_BIND_CODE(0x006f6330,
            nfs::array::AddKey<0x150u, nfs::array::Reserve_6ef850, 0x2a0u>);
NFS_DIAGNOSTIC_CODE(0x006f6330,
            nfs::array::AddKey<0x150u, nfs::array::Reserve_6ef850, 0x2a0u>);
NFS_BIND_CODE(0x006f6480,
            nfs::array::AddKey<0x50u, nfs::array::Reserve_6ef960, 0xa0u>);
NFS_DIAGNOSTIC_CODE(0x006f6480,
            nfs::array::AddKey<0x50u, nfs::array::Reserve_6ef960, 0xa0u>);
NFS_BIND_CODE(0x006f65b0,
            nfs::array::AddKey<0x47d0u, nfs::array::Reserve_6efa70, 0x8fa0u>);
NFS_DIAGNOSTIC_CODE(0x006f65b0,
            nfs::array::AddKey<0x47d0u, nfs::array::Reserve_6efa70, 0x8fa0u>);

NFS_BIND_CODE(0x00676540, nfs::array::ClaimKey<0x510u, nfs::array::Reserve_6749e0>);
NFS_DIAGNOSTIC_CODE(0x00676540, nfs::array::ClaimKey<0x510u, nfs::array::Reserve_6749e0>);
NFS_BIND_CODE(0x006f3f10, nfs::array::ClaimKey<0x150u, nfs::array::Reserve_6ef850>);
NFS_DIAGNOSTIC_CODE(0x006f3f10, nfs::array::ClaimKey<0x150u, nfs::array::Reserve_6ef850>);
NFS_BIND_CODE(0x006f3fa0, nfs::array::ClaimKey<0x50u, nfs::array::Reserve_6ef960>);
NFS_DIAGNOSTIC_CODE(0x006f3fa0, nfs::array::ClaimKey<0x50u, nfs::array::Reserve_6ef960>);
NFS_BIND_CODE(0x006f4020, nfs::array::ClaimKey<0x47d0u, nfs::array::Reserve_6efa70>);
NFS_DIAGNOSTIC_CODE(0x006f4020, nfs::array::ClaimKey<0x47d0u, nfs::array::Reserve_6efa70>);

NFS_BIND_CODE(0x0067da60, nfs::array::RemoveKey<0x510u, 0xa20u,
                                              0x006755b0u>);
NFS_DIAGNOSTIC_CODE(0x0067da60, nfs::array::RemoveKey<0x510u, 0xa20u,
                                              0x006755b0u>);
NFS_BIND_CODE(0x006f6390, nfs::array::RemoveKey<0x150u, 0x2a0u,
                                              0x006ef8c0u>);
NFS_DIAGNOSTIC_CODE(0x006f6390, nfs::array::RemoveKey<0x150u, 0x2a0u,
                                              0x006ef8c0u>);
NFS_BIND_CODE(0x006f6610, nfs::array::RemoveKey<0x47d0u, 0x8fa0u,
                                              0x006efae0u>);
NFS_DIAGNOSTIC_CODE(0x006f6610, nfs::array::RemoveKey<0x47d0u, 0x8fa0u,
                                              0x006efae0u>);

NFS_BIND_CODE(0x006f59c0,
            nfs::array::CompactLists<0x150u, 0x006ebef0u, 0x006ef8c0u>);
NFS_DIAGNOSTIC_CODE(0x006f59c0,
            nfs::array::CompactLists<0x150u, 0x006ebef0u, 0x006ef8c0u>);
NFS_BIND_CODE(0x006f5ba0,
            nfs::array::CompactLists<0x50u, 0x006ebf70u, 0x006ef9d0u>);
NFS_DIAGNOSTIC_CODE(0x006f5ba0,
            nfs::array::CompactLists<0x50u, 0x006ebf70u, 0x006ef9d0u>);
NFS_BIND_CODE(0x006f5d60,
            nfs::array::CompactLists<0x510u, 0x006ebff0u, 0x006755b0u>);
NFS_DIAGNOSTIC_CODE(0x006f5d60,
            nfs::array::CompactLists<0x510u, 0x006ebff0u, 0x006755b0u>);
NFS_BIND_CODE(0x006f5ed0,
            nfs::array::CompactLists<0x47d0u, 0x006ec070u, 0x006efae0u>);
NFS_DIAGNOSTIC_CODE(0x006f5ed0,
            nfs::array::CompactLists<0x47d0u, 0x006ec070u, 0x006efae0u>);

NFS_BIND_CODE(0x006f5a70,
            nfs::array::PromoteThenCompact<0x150u, 0x006ebef0u, 0x006ef8c0u,
                                           nfs::array::Reserve_6ef850>);
NFS_DIAGNOSTIC_CODE(0x006f5a70,
            nfs::array::PromoteThenCompact<0x150u, 0x006ebef0u, 0x006ef8c0u,
                                           nfs::array::Reserve_6ef850>);
NFS_BIND_CODE(0x006f5c40,
            nfs::array::PromoteThenCompact<0x50u, 0x006ebf70u, 0x006ef9d0u,
                                           nfs::array::Reserve_6ef960>);
NFS_DIAGNOSTIC_CODE(0x006f5c40,
            nfs::array::PromoteThenCompact<0x50u, 0x006ebf70u, 0x006ef9d0u,
                                           nfs::array::Reserve_6ef960>);
NFS_BIND_CODE(0x006f5e10,
            nfs::array::PromoteThenCompact<0x510u, 0x006ebff0u, 0x006755b0u,
                                           nfs::array::Reserve_6749e0>);
NFS_DIAGNOSTIC_CODE(0x006f5e10,
            nfs::array::PromoteThenCompact<0x510u, 0x006ebff0u, 0x006755b0u,
                                           nfs::array::Reserve_6749e0>);
NFS_BIND_CODE(0x006f5f80,
            nfs::array::PromoteThenCompact<0x47d0u, 0x006ec070u, 0x006efae0u,
                                           nfs::array::Reserve_6efa70>);
NFS_DIAGNOSTIC_CODE(0x006f5f80,
            nfs::array::PromoteThenCompact<0x47d0u, 0x006ec070u, 0x006efae0u,
                                           nfs::array::Reserve_6efa70>);
