#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::sim {

struct __attribute__((may_alias)) ObjectEntry {
    unsigned objectWord;
    unsigned active;
};

struct ObjectEntryList;
struct ObjectEntryListEntries;
struct __attribute__((may_alias)) ObjectEntryListPolicy {
    void* unknown00;
    using Allocate = ObjectEntry* NFS_THISCALL(ObjectEntryList*, unsigned, unsigned);
    Allocate* volatile allocate;
    using Free = void NFS_THISCALL(ObjectEntryList*, ObjectEntry*, unsigned);
    Free* volatile free;
    using Grow = unsigned NFS_THISCALL(ObjectEntryList*, unsigned);
    Grow* volatile grow;
    void* unknown10;
    using Prepare = void NFS_THISCALL(ObjectEntryList*, unsigned);
    Prepare* volatile prepare;
};

struct __attribute__((may_alias)) ObjectEntryList {
    union {
        void** vtable;
        ObjectEntryListPolicy* policy;
    };
    ObjectEntry* entries;
    unsigned capacity;
    unsigned count;

    void InitializeStorage(ObjectEntryListPolicy* initialPolicy);
    void Reserve(unsigned requested);
    void Append(const ObjectEntry& entry);
    ObjectEntry* Erase(ObjectEntry* first, ObjectEntry* last);
    void DestroyStorage(ObjectEntryListPolicy* ownerPolicy,
                        ObjectEntryListPolicy* basePolicy);

private:
    friend struct ObjectEntryListEntries;
    void ReserveArgument(unsigned& requested);
    unsigned AppendArgument(const ObjectEntry* const& entry);
    friend struct ObjectEntryEraseEntry;
    ObjectEntry* EraseArguments(unsigned& first, unsigned& last, unsigned* registers);
};

static_assert(sizeof(ObjectEntry) == 8);
static_assert(sizeof(ObjectEntryList) == 16);
static_assert(sizeof(ObjectEntryListPolicy) == 24);
static_assert(offsetof(ObjectEntryListPolicy, allocate) == 4);
static_assert(offsetof(ObjectEntryListPolicy, free) == 8);
static_assert(offsetof(ObjectEntryListPolicy, grow) == 12);
static_assert(offsetof(ObjectEntryListPolicy, prepare) == 20);
static_assert(offsetof(ObjectEntryList, entries) == 4);
static_assert(offsetof(ObjectEntryList, capacity) == 8);
static_assert(offsetof(ObjectEntryList, count) == 12);

struct alignas(8) EntityObjectListStorage {
    ObjectEntryList retired;
    unsigned char unk_10[0x40];
    ObjectEntryList active;
    unsigned char unk_60[0x40];
    unsigned total;
    unsigned char unk_a4[4];
};

static_assert(offsetof(EntityObjectListStorage, retired) == 0x00);
static_assert(offsetof(EntityObjectListStorage, active) == 0x50);
static_assert(offsetof(EntityObjectListStorage, total) == 0xa0);
static_assert(sizeof(EntityObjectListStorage) == 0xa8);

struct __attribute__((may_alias)) VehicleObjectListStorage {
    ObjectEntryList retired;
    unsigned char unk_10[0x500];
    ObjectEntryList active;
    unsigned char unk_520[0x500];
    unsigned total;
    unsigned char unk_a24[4];
};
static_assert(offsetof(VehicleObjectListStorage, retired) == 0);
static_assert(offsetof(VehicleObjectListStorage, active) == 0x510);
static_assert(offsetof(VehicleObjectListStorage, total) == 0xa20);
static_assert(offsetof(VehicleObjectListStorage, unk_a24) == 0xa24);
static_assert(sizeof(VehicleObjectListStorage) == 0xa28);

struct __attribute__((may_alias)) ActivityObjectListStorage {
    ObjectEntryList retired;
    unsigned char unk_10[0x140];
    ObjectEntryList active;
    unsigned char unk_160[0x140];
    unsigned total;
    unsigned char unk_2a4[4];
};
static_assert(offsetof(ActivityObjectListStorage, retired) == 0);
static_assert(offsetof(ActivityObjectListStorage, active) == 0x150);
static_assert(offsetof(ActivityObjectListStorage, total) == 0x2a0);
static_assert(offsetof(ActivityObjectListStorage, unk_2a4) == 0x2a4);
static_assert(sizeof(ActivityObjectListStorage) == 0x2a8);

struct __attribute__((may_alias)) ModelObjectListStorage {
    ObjectEntryList retired;
    unsigned char unk_10[0x47c0];
    ObjectEntryList active;
    unsigned char unk_47e0[0x47c0];
    unsigned total;
    unsigned char unk_8fa4[8];
};
static_assert(offsetof(ModelObjectListStorage, retired) == 0);
static_assert(offsetof(ModelObjectListStorage, active) == 0x47d0);
static_assert(offsetof(ModelObjectListStorage, total) == 0x8fa0);
static_assert(offsetof(ModelObjectListStorage, unk_8fa4) == 0x8fa4);
static_assert(sizeof(ModelObjectListStorage) == 0x8fac);

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern EntityObjectListStorage entityObjectLists;
extern VehicleObjectListStorage vehicleObjectLists __asm__("vehicleObjectLists");
extern ActivityObjectListStorage activityObjectLists __asm__("activityObjectLists");
extern ModelObjectListStorage modelObjectLists __asm__("modelObjectLists");
#endif
}  // namespace detail

inline EntityObjectListStorage& EntityListStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::entityObjectLists;
#else
    return *reinterpret_cast<EntityObjectListStorage*>(0x009891c8u);
#endif
}

inline VehicleObjectListStorage& VehicleListStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::vehicleObjectLists;
#else
    return *reinterpret_cast<VehicleObjectListStorage*>(0x00934D90u);
#endif
}

inline ActivityObjectListStorage& ActivityListStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::activityObjectLists;
#else
    return *reinterpret_cast<ActivityObjectListStorage*>(0x00988F20u);
#endif
}

inline ModelObjectListStorage& ModelListStorage() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::modelObjectLists;
#else
    return *reinterpret_cast<ModelObjectListStorage*>(0x00989270u);
#endif
}

// The stock entry points pass the whole list pair in ECX.
struct EntityListLocation {
    [[gnu::always_inline]] static inline ::nfs::Address Address() {
        return reinterpret_cast<::nfs::Address>(&EntityListStorage());
    }
};

struct VehicleListLocation {
    [[gnu::always_inline]] static inline ::nfs::Address Address() {
        return reinterpret_cast<::nfs::Address>(&VehicleListStorage());
    }
};

struct ActivityListLocation {
    [[gnu::always_inline]] static inline ::nfs::Address Address() {
        return reinterpret_cast<::nfs::Address>(&ActivityListStorage());
    }
};

struct ModelListLocation {
    [[gnu::always_inline]] static inline ::nfs::Address Address() {
        return reinterpret_cast<::nfs::Address>(&ModelListStorage());
    }
};

// A borrowed view of persistent simulation storage. The two lists use the
// storage's allocation policy; destroying this view does not destroy objects.
class DeferredObjectLists {
public:
    DeferredObjectLists(ObjectEntryList& retired, ObjectEntryList& active,
                        unsigned& total)
        : retired_(retired), active_(active), total_(total) {}

    static void* NFS_THISCALL InitializeEntityStorage(void* storage)
        __attribute__((force_align_arg_pointer));
    static void* NFS_THISCALL InitializeModelStorage(void* storage)
        __attribute__((force_align_arg_pointer));

    void Register(unsigned objectWord);
    bool Retire(unsigned objectWord);
    void Remove(unsigned objectWord);
    void Collect();
    void Shutdown();
    void DestroyStorage(ObjectEntryListPolicy* ownerPolicy,
                        ObjectEntryListPolicy* basePolicy);

private:
    void InitializeStorage(ObjectEntryListPolicy* initialPolicy, unsigned capacity);
    void Push(ObjectEntryList& list, unsigned objectWord);
    void PushCopy(ObjectEntryList& list, const ObjectEntry& entry);
    void EnsureCapacity(ObjectEntryList& list);
    static void RemoveValue(ObjectEntryList& list, unsigned objectWord);
    static void DropInactive(ObjectEntryList& list);

    ObjectEntryList& retired_;
    ObjectEntryList& active_;
    unsigned& total_;
};

void CollectObjectLists();
void ShutdownObjectLists();
DeferredObjectLists VehicleObjectLists();
DeferredObjectLists ModelObjectLists();
DeferredObjectLists ActivityObjectLists();
DeferredObjectLists EntityObjectLists();

}  // namespace nfs::sim
