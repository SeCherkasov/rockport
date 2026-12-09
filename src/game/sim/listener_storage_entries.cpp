#include "game/sim/listener_storage.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sim {
struct ListenerStorageEntries {
    static void Insert(void* vector, ListenerInsertArguments& arguments) {
        auto* const storage = reinterpret_cast<ListenerStorage*>(
            reinterpret_cast<unsigned>(vector) + 4u);
        storage->InsertArguments(arguments);
    }
    static void ReserveKeys(void* vector, const unsigned& capacity) {
        auto* const storage = reinterpret_cast<SourceKeyStorage*>(
            reinterpret_cast<unsigned>(vector) + 4u);
        storage->ReserveArgument(capacity);
    }
    static void ReserveListeners(void* vector, const unsigned& capacity) {
        auto* const storage = reinterpret_cast<ListenerStorage*>(
            reinterpret_cast<unsigned>(vector) + 4u);
        storage->ReserveArgument(capacity);
    }
};
__attribute__((naked)) void NFS_THISCALL ReserveSourceKeys(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&ListenerStorageEntries::ReserveKeys));
}
}
namespace nfs::stl {
__attribute__((naked)) void NFS_THISCALL InsertN16_6fa4d0(
    void*, unsigned char*, unsigned, const void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $12"
                 :: "i"(&sim::ListenerStorageEntries::Insert));
}
__attribute__((naked)) void NFS_THISCALL Reserve_6fb150(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P0\n\t"
                 "lea 8(%%esp),%%esp\n\tret $4"
                 :: "i"(&sim::ListenerStorageEntries::ReserveListeners));
}
}
NFS_BIND_CODE(0x006fa4d0, nfs::stl::InsertN16_6fa4d0);
NFS_DIAGNOSTIC_CODE(0x006fa4d0, nfs::stl::InsertN16_6fa4d0);
NFS_BIND_CODE(0x006fb050, nfs::sim::ReserveSourceKeys);
NFS_DIAGNOSTIC_CODE(0x006fb050, nfs::sim::ReserveSourceKeys);
NFS_BIND_CODE(0x006fb150, nfs::stl::Reserve_6fb150);
NFS_DIAGNOSTIC_CODE(0x006fb150, nfs::stl::Reserve_6fb150);
