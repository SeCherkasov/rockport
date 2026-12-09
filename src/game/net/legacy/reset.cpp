#include "game/net/rooms/request_storage.h"
#include "game/net/containers/filtered_list.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL Detach_79b780(void* self);
}  // namespace nfs::net
namespace nfs::stl {
void NFS_THISCALL EraseSubtree_794ef0(void* self, void* root);
}  // namespace nfs::stl
namespace nfs::sweep13 {
}  // namespace nfs::sweep13



namespace nfs::net {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
// A thiscall body with no stack words and a bare `ret`.
using Plain7906b0Fn = void NFS_THISCALL(void* self);

}  // namespace

// 0x00794EF0: thiscall, `ret 0x4` -- erases a subtree of the tree.
using Erase79b890Fn = void NFS_THISCALL(void* tree, void* root);

// 0x0079B890, 142 bytes. Resets the object: detaches it (0x0079B780),
// erases its tree (0x00794EF0 from the head's +0x04) and closes the head on
// itself with a zero count, then zeroes +0x14, +0x18, +0xF4, +0xF8, +0xFC
// and the bytes +0x10C and +0x10D, puts 0x80000000 at +0xF0 and -1 at
// +0x100, +0x104 and +0x108, and zeroes the 0x35 words at +0x1C with -1 in
// the first. Thiscall, bare `ret`.
void NFS_THISCALL Reset_79b890(void* self) {
    ::nfs::Named<Plain7906b0Fn>(&::nfs::net::Detach_79b780)(self);
    ::nfs::Named<Erase79b890Fn>(&::nfs::stl::EraseSubtree_794ef0)(
        self, At<void*>(static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04, 0x4));
    At<void*>(static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04, 0x4) = static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_08, 0u) = 0;
    At<void*>(static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04, 0x0) = static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04;
    At<void*>(static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04, 0x8) = static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_14, 0u) = 0;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_18, 0u) = 0;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_f8, 0u) = 0;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_fc, 0u) = 0;
    static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_f0 = 0x80000000u;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_f4, 0u) = 0;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_108, 0u) = -1;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_100, 0u) = -1;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_104, 0u) = -1;
    static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_10c = 0u;
    static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_10d = 0u;
    char* const block = reinterpret_cast<char*>(&static_cast<RegistryRuntimePrefix*>(self)->field_1c);
    ::nfs::FillWords(block, 0u, 0x35u);
    At<int>(block, 0x0) = -1;
}
namespace {

// KERNEL32 InterlockedIncrement / InterlockedDecrement import slots.
using Interlocked7906b0Fn = long NFS_STDCALL(long* counter);

}  // namespace

// 0x0079BAC0: cdecl, no words -- the session table (made on first use).
using Table79bc10Fn = char*();
// 0x00794E70: thiscall, `ret 0x8` -- finds a key in the table's tree.
using Find79bc10Fn = void NFS_THISCALL(void* table, char** result,
                                       const int* key);
// 0x0083E440: cdecl, two words. 0x0083E480: cdecl, one word.
using Retain79bc10Fn = unsigned (void* handle, int add);
using Release79bc10Fn = int(void* handle);
// The table's notice at +0x14: cdecl, three words.
using Notice79bc10Fn = void(int kind, int message, void* context);

// 0x0079BC10, 142 bytes. A lobby callback: finds the key given third in
// the session table (0x0079BAC0, 0x00794E70) and, when present, stores the
// second word at the node's +0x10; then under the lock 0x009B441C /
// counter 0x009B4438, when the table holds a handle (+0x0C), retains it
// once (0x0083E440 with 1), releases it (0x0083E480) and, with a notice at
// +0x14, calls it with (2, 0, +0x18). The first word is not read. Cdecl,
// bare `ret`.
void Update_79bc10(void* /*unused*/, int value, int key) {
    char* const table = ::nfs::CodeAt<Table79bc10Fn>(0x0079bac0u)();
    char* node;
    ::nfs::CodeAt<Find79bc10Fn>(0x00794e70u)(table, &node, &key);
    if (node == At<char*>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(table))->field_04, 0u)) {
        return;
    }
    At<int>(node, 0x10) = value;
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    if (static_cast<RegistryRuntimePrefix*>(static_cast<void*>(table))->field_0c != nullptr) {
        ::nfs::net::FilteredList::MarkHeavy(static_cast<RegistryRuntimePrefix*>(static_cast<void*>(table))->field_0c,
                                                  1);
        ::nfs::net::FilteredList::Refresh(static_cast<::nfs::net::FilteredList*>(static_cast<RegistryRuntimePrefix*>(static_cast<void*>(table))->field_0c));
        if (At<Notice79bc10Fn*>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(table))->field_14, 0u) != nullptr) {
            At<Notice79bc10Fn*>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(table))->field_14, 0u)(2, 0, static_cast<RegistryRuntimePrefix*>(static_cast<void*>(table))->field_18);
        }
    }
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079b890, nfs::net::Reset_79b890);
NFS_DIAGNOSTIC_CODE(0x0079b890, nfs::net::Reset_79b890);
NFS_BIND_CODE(0x0079bc10, nfs::net::Update_79bc10);
NFS_DIAGNOSTIC_CODE(0x0079bc10, nfs::net::Update_79bc10);
