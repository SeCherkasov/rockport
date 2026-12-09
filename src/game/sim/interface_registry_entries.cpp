#include "game/sim/interface_registry.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sim {
struct InterfaceRegistryEntries {
    static void* Initialize(void* storage, const unsigned& capacity) {
        return InterfaceRegistry::InitializeArgument(storage, capacity);
    }
    static void Reserve(void* storage, const unsigned& capacity) {
        static_cast<InterfaceRegistry*>(storage)->ReserveArgument(capacity);
    }
    static void* Find(void* storage, unsigned& key) {
        return static_cast<InterfaceRegistry*>(storage)->FindArgument(key);
    }
    static void* Insert(void* storage, unsigned& key, const void* const& value) {
        return static_cast<InterfaceRegistry*>(storage)->InsertArguments(key, value);
    }
    static void* Remove(void* storage, const void*& value) {
        return static_cast<InterfaceRegistry*>(storage)->RemoveArgument(value);
    }
};
}  // namespace nfs::sim

namespace nfs::race {
__attribute__((naked)) void* NFS_THISCALL Construct_5d8660(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&sim::InterfaceRegistryEntries::Initialize));
}
}  // namespace nfs::race
namespace nfs::stl {
__attribute__((naked)) void NFS_THISCALL Reserve_5d7120(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&sim::InterfaceRegistryEntries::Reserve));
}
__attribute__((naked)) void* NFS_THISCALL SortedFindValue8(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&sim::InterfaceRegistryEntries::Find));
}
__attribute__((naked)) void* NFS_THISCALL SortedInsert8(void*, unsigned, const void*) {
    asm volatile("lea 8(%%esp),%%edx\n\tlea 4(%%esp),%%eax\n\t"
                 "push %%edx\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 12(%%esp),%%esp\n\tret $8"
                 :: "i"(&sim::InterfaceRegistryEntries::Insert));
}
__attribute__((naked)) void* NFS_THISCALL SortedRemoveValue8(void*, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&sim::InterfaceRegistryEntries::Remove));
}
}  // namespace nfs::stl

NFS_BIND_CODE(0x005d8660, nfs::race::Construct_5d8660);
NFS_DIAGNOSTIC_CODE(0x005d8660, nfs::race::Construct_5d8660);
NFS_BIND_CODE(0x005d7120, nfs::stl::Reserve_5d7120);
NFS_DIAGNOSTIC_CODE(0x005d7120, nfs::stl::Reserve_5d7120);
