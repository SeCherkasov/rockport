#pragma once

#include "game/sim/registered_interface.h"

namespace nfs::sim {
struct ManagerInterfaceEntries;

// These registrations share the established two-word registry-link layout.
// Their keys, initial tables and singleton publication remain distinct.
struct __attribute__((may_alias)) TimeManagerInterface : RegisteredInterface {
    static unsigned Key();
    static TimeManagerInterface* Initialize(void* storage, void* registry);
    void* Release();
    static void NFS_THISCALL ReleaseStorage(void* storage);
    TimeManagerInterface* Delete(unsigned flags);
private:
    friend struct ManagerInterfaceEntries;
    TimeManagerInterface* DeleteArgument(const volatile unsigned& flags);
};
struct __attribute__((may_alias)) StateManagerInterface : RegisteredInterface {
    static unsigned Key();
    static StateManagerInterface* Initialize(void* storage, void* registry);
    void* Release();
    static void NFS_THISCALL ReleaseStorage(void* storage);
    StateManagerInterface* Delete(unsigned flags);
private:
    friend struct ManagerInterfaceEntries;
    StateManagerInterface* DeleteArgument(const volatile unsigned& flags);
};
struct __attribute__((may_alias)) GameStateInterface : RegisteredInterface {
    static unsigned Key();
    static GameStateInterface* Initialize(void* storage, void* registry);
    void* Release();
    static void NFS_THISCALL ReleaseStorage(void* storage);
    GameStateInterface* Delete(unsigned flags);
private:
    friend struct ManagerInterfaceEntries;
    GameStateInterface* DeleteArgument(const volatile unsigned& flags);
};
static_assert(sizeof(TimeManagerInterface) == 8);
static_assert(sizeof(StateManagerInterface) == 8);
static_assert(sizeof(GameStateInterface) == 8);
static_assert(offsetof(TimeManagerInterface, table) == 0);
static_assert(offsetof(TimeManagerInterface, registry) == 4);
static_assert(offsetof(StateManagerInterface, table) == 0);
static_assert(offsetof(StateManagerInterface, registry) == 4);
static_assert(offsetof(GameStateInterface, table) == 0);
static_assert(offsetof(GameStateInterface, registry) == 4);
}  // namespace nfs::sim
