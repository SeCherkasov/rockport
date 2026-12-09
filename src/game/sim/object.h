#pragma once

#include <bit>
#include <cstddef>
#include <type_traits>
#include "core/original.h"
#include "game/sim/registered_interface.h"
#include "game/sim/interface_registry.h"

namespace nfs::sim {

struct SimObjectEntries;
struct ServicePublicationEntries;
struct SingleServiceSlot;

struct ObjectService;
struct __attribute__((may_alias)) ObjectServiceTable {
    void* unknown00;
    using CloseEntry = void NFS_THISCALL(ObjectService*);
    CloseEntry* volatile close;
};
struct __attribute__((may_alias)) ObjectService {
    ObjectServiceTable* volatile table;
    unsigned unknown04;
    unsigned unknown08;
    unsigned char volatile closed;
};

// The common object owns its interface registry, but only borrows task tokens
// and services. Derived objects start immediately after this observed base.
struct __attribute__((may_alias)) SimObject {
    unsigned volatile table;
    void* volatile registrationList;
    RegisteredInterface taskInterface;
    InterfaceRegistry interfaceRegistry;
    unsigned unknown20;
    unsigned volatile taskCount;
    unsigned volatile serviceCount;

    static SimObject* Initialize(void* storage, unsigned kind);
    void Destroy();
    // Derived native destruction chains transport the base cleanup's full
    // physical pointer reply; it is not an application success status.
    void* DestroyResult();
    // Native scalar deletion: by-value flags, full storage pointer result.
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    void* AddTaskEncoded(const void* key, unsigned levelBits,
                         unsigned rateBits, unsigned flags);
    template<class Level, class Rate, class Flags>
    void* AddTask(const void* key, Level level, Rate rate, Flags flags) {
        return AddTaskEncoded(key, TaskWord(level), TaskWord(rate), TaskWord(flags));
    }
    void RemoveTask(const void* token);
    void CloseService(void* service);
    void* PostService(unsigned hash, const void* description);

private:
    friend struct SimObjectEntries;
    friend struct ServicePublicationEntries;
    friend struct SingleServiceSlot;
    template<class T>
    static unsigned TaskWord(T value) {
        if constexpr (std::is_same_v<T, float>) return std::bit_cast<unsigned>(value);
        else if constexpr (std::is_pointer_v<T>) return reinterpret_cast<unsigned>(value);
        else if constexpr (std::is_same_v<T, std::nullptr_t>) return 0;
        else return static_cast<unsigned>(value);
    }
    void* PostServiceArguments(volatile unsigned* arguments);
    void* AddTaskArguments(const unsigned& key, const unsigned& level,
                            const unsigned& rate, const unsigned& flags);
};

static_assert(sizeof(SimObject) == 0x2c);
static_assert(offsetof(SimObject, table) == 0);
static_assert(offsetof(SimObject, registrationList) == 4);
static_assert(offsetof(SimObject, taskInterface) == 8);
static_assert(offsetof(SimObject, interfaceRegistry) == 0x10);
static_assert(offsetof(SimObject, taskCount) == 0x24);
static_assert(offsetof(SimObject, serviceCount) == 0x28);
static_assert(offsetof(ObjectService, closed) == 0xc);
static_assert(offsetof(ObjectServiceTable, close) == 4);

}  // namespace nfs::sim
