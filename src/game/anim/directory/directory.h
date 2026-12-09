#pragma once

#include <cstddef>
#include "game/anim/directory/control_scenarios.h"

namespace nfs::anim {

// WorldAnimInstanceDirectory's shared storage. The constructor initializes
// its five embedded rings; pool pointers become valid during InitializePools.
struct DirectoryEntries;
struct DirectoryLifecycleEntries;
struct DirectoryInstanceEntries;
struct DirectoryValueEntries;
struct __attribute__((may_alias)) DirectoryLink { DirectoryLink* volatile next; DirectoryLink* volatile previous; };
struct __attribute__((may_alias)) WorldAnimInstanceDirectory {
    union {
        struct { void* field_0; void* field_4; void* field_8; void* field_c; void* field_10; };
        void* volatile pools[5];
    };
    union { unsigned char field_14; unsigned char volatile poolsReady; };
    union { unsigned char field_15; unsigned char volatile deinitializing; };
    unsigned char pad_16[2];
    union { void* field_18[3]; void* volatile scenarios[3]; ControlScenarios controlScenarios; };
    union { struct { void* field_24; void* field_28; }; DirectoryLink loadedPayloads; };
    union { struct { void* field_2c; void* field_30; }; DirectoryLink treeDefinitions; };
    union { struct { void* field_34; void* field_38; }; DirectoryLink instances; };
    union { struct { void* field_3c; void* field_40; }; DirectoryLink unknown3c; };
    union { struct { void* field_44; void* field_48; }; DirectoryLink activeInstances; };

    unsigned unknown4c;

    static constexpr auto SharedAddress();
    static WorldAnimInstanceDirectory& Shared();
    WorldAnimInstanceDirectory* Initialize();
    void Destroy();
    void InitializePools();
    void Deinitialize(unsigned char release, unsigned char keepEntries);
    void* GetScenario(int index);
    int CountInstances();
    void* FindInstanceByOwner(const void* owner);
    void* FindTreeDefinition(const void* key);
    void* FindLoadedPayload(const void* key);
    void AppendLoadedPayload(unsigned value);
    void AppendTreeDefinition(void* entry);
    void RemoveTreeDefinitions();
    void AddInstance(void* value);
    void RemoveAllInstanceEntries();
    void RemoveTreeDefinition(const void* key);
    void AppendInstanceValue(unsigned value);
    void RemoveInstanceValue(const void* value);
    void RemoveLoadedPayload(const void* value);
    void RemoveInstance(const void* value);
private:
    friend struct DirectoryEntries;
    friend struct DirectoryLifecycleEntries;
    friend struct DirectoryInstanceEntries;
    friend struct DirectoryValueEntries;
    void AppendInstanceValueArgument(const volatile unsigned& value);
    void RemoveInstanceValueArgument(const void* const volatile& value);
    void RemoveLoadedArgumentValue(const void* const volatile& value);
    void RemoveInstanceArgument(const void* const volatile& value);
    struct DefinitionDispatch { void* node; void** table; };
    void AddInstanceArgument(void* const volatile& value);
    bool PrepareDefinitionRemoval(const void* const volatile& key, DefinitionDispatch& dispatch);
    void EnsurePools();
    void DeinitializeArguments(const volatile unsigned* words);
    void* GetScenarioArgument(const volatile int& index);
    void* FindInstanceArgument(const void* const volatile& owner);
    void* FindTreeArgument(const void* const volatile& key);
    void* FindLoadedArgument(const void* const volatile& key);
    void AppendLoadedArgument(const volatile unsigned& value);
    void AppendTreeArgument(void* const volatile& entry);
};
static_assert(offsetof(WorldAnimInstanceDirectory, field_0) == 0x0);
static_assert(offsetof(WorldAnimInstanceDirectory, field_4) == 0x4);
static_assert(offsetof(WorldAnimInstanceDirectory, field_8) == 0x8);
static_assert(offsetof(WorldAnimInstanceDirectory, field_c) == 0xc);
static_assert(offsetof(WorldAnimInstanceDirectory, field_10) == 0x10);
static_assert(offsetof(WorldAnimInstanceDirectory, field_14) == 0x14);
static_assert(offsetof(WorldAnimInstanceDirectory, field_15) == 0x15);
// 0x0044D2B0 deletes/replaces exactly three scenario pointers.
static_assert(offsetof(WorldAnimInstanceDirectory, field_18) == 0x18);
static_assert(offsetof(WorldAnimInstanceDirectory, controlScenarios) == 0x18);

// 0x00450450 initializes five distinct next/previous pairs;
// 0x0044BF30/0x0044EB20 walk +0x2C and 0x0044EEA0 appends at +0x44.
// These fixed links establish no node count or callback-graph extent.
static_assert(offsetof(WorldAnimInstanceDirectory, field_24) == 0x24);
static_assert(offsetof(WorldAnimInstanceDirectory, field_28) == 0x28);
static_assert(offsetof(WorldAnimInstanceDirectory, field_2c) == 0x2c);
static_assert(offsetof(WorldAnimInstanceDirectory, field_30) == 0x30);
static_assert(offsetof(WorldAnimInstanceDirectory, field_34) == 0x34);
static_assert(offsetof(WorldAnimInstanceDirectory, field_38) == 0x38);
static_assert(offsetof(WorldAnimInstanceDirectory, field_3c) == 0x3c);
static_assert(offsetof(WorldAnimInstanceDirectory, field_40) == 0x40);
static_assert(offsetof(WorldAnimInstanceDirectory, field_44) == 0x44);
static_assert(offsetof(WorldAnimInstanceDirectory, field_48) == 0x48);

static_assert(offsetof(WorldAnimInstanceDirectory, unknown4c) == 0x4c);
static_assert(sizeof(WorldAnimInstanceDirectory) == 0x50);

namespace detail {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
alignas(16) extern WorldAnimInstanceDirectory worldAnimDirectory;
#endif
}  // namespace detail

// The player tail entry needs this as an immediate, without a call or a load.
constexpr auto WorldAnimInstanceDirectory::SharedAddress() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return &detail::worldAnimDirectory;
#else
    return 0x0090db50u;
#endif
}

inline WorldAnimInstanceDirectory& WorldAnimInstanceDirectory::Shared() {
    return *reinterpret_cast<WorldAnimInstanceDirectory*>(SharedAddress());
}

// The counted pool operations take a cell address and retain their own load.
template <unsigned Index>
struct DirectoryPoolSlot {
    static_assert(Index < 5);
    static inline unsigned Address() {
        return reinterpret_cast<unsigned>(&WorldAnimInstanceDirectory::Shared().pools[Index]);
    }
};

}  // namespace nfs::anim
