#include "game/containers/ordered_tree_sentinels.h"
#include "game/net/platform/registryruntimeprefix.h"
#include "game/runtime/exit_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::thread {
}  // namespace nfs::thread


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
void NFS_THISCALL Reset_79b890(void* self);
}  // namespace nfs::net
namespace nfs::thread {
}  // namespace nfs::thread



// Bodies of EA library unit 01 that have no file of their own yet.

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

// 0x00794F80: cdecl, no words -- the lobby singleton at 0x009B57D8.
using Lobby7950f0Fn = char*();

// 0x0079B9C0, 112 bytes. Tree destructor: 0x0079B890 (thiscall) resets
// the tree, EraseRange 0x0079B020 (thiscall, `ret 0xc`) takes out
// [begin = head->left, end = head) with its answer written to a one-word
// local, and the head node (0x18 bytes) goes back to gFastMem through
// 0x005D0370 (thiscall on 0x00925B30, `ret 0xc`) when present; +0x4 and
// +0x8 are cleared either way. Thiscall, bare `ret`; FuncInfo 0x008E6938.
using Reset79b9c0Fn = void NFS_THISCALL(void* self);
using Erase79b9c0Fn = void** NFS_THISCALL(void* self, void** result,
                                          void* first, void* last);

void NFS_THISCALL Destroy_79b9c0(void* self) {
    ::nfs::Named<Reset79b9c0Fn>(&::nfs::net::Reset_79b890)(self);
    void* const head = static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04;
    void* result = nullptr;
    ::nfs::CodeAt<Erase79b9c0Fn>(0x0079b020u)(self, &result,
                                              At<void*>(head, 0x0), head);
    void* const node = static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04;
    if (node != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, node, 0x18u, nullptr);
    }
    static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04 = nullptr;
    static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_08 = 0u;
}
// 0x00792860: cdecl, no words -- a fresh tree head from the fast pool.

// 0x0079BA30, 131 bytes. The session table's constructor: a fresh head at
// +0x04 (0x00792860) marked as head (+0x15) and closed on itself, the words
// +0x08..+0x18 and +0xF4 and the bytes +0x10C, +0x10D zero, 0x80000000 at
// +0xF0, -1 at +0x100, +0x104 and +0x108, and the 0x35 words at +0x1C zero
// with -1 in the first. Answers the object. Thiscall, bare `ret`.
void* NFS_THISCALL Construct_79ba30(void* self) {
    char* const head = static_cast<char*>(::nfs::containers::AllocateSentinel_792860());
    ::nfs::StoreWord<char*>(&static_cast<RegistryRuntimePrefix*>(self)->field_04, 0u, head);
    At<unsigned char>(head, 0x15) = 1u;
    At<void*>(static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04, 0x4) = static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04;
    At<void*>(static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04, 0x0) = static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04;
    At<void*>(static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04, 0x8) = static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_04;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_08, 0u) = 0;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_0c, 0u) = 0;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_10, 0u) = 0;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_14, 0u) = 0;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_18, 0u) = 0;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_f4, 0u) = 0;
    static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_10c = 0u;
    static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_10d = 0u;
    static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_f0 = 0x80000000u;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_100, 0u) = -1;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_104, 0u) = -1;
    At<int>(&static_cast<RegistryRuntimePrefix*>(static_cast<void*>(self))->field_108, 0u) = -1;
    char* const block = reinterpret_cast<char*>(&static_cast<RegistryRuntimePrefix*>(self)->field_1c);
    ::nfs::FillWords(block, 0u, 0x35u);
    At<int>(block, 0x0) = -1;
    return self;
}

}  // namespace nfs::net

namespace nfs::sweep13 {
namespace {

alignas(16) constinit net::RegistryRuntimePrefix lobbyRegistry{};
constinit unsigned lobbyRegistryInitializationGuard{};

net::RegistryRuntimePrefix& LobbyRegistry() {
    return lobbyRegistry;
}

unsigned& LobbyRegistryInitializationGuard() {
    return lobbyRegistryInitializationGuard;
}

}  // namespace

// 0x0079BAC0 tests the low byte and sets bit 0 of the full initialization word.
void* GetSingleton_79bac0() {
    auto& guard = LobbyRegistryInitializationGuard();
    if ((reinterpret_cast<unsigned char&>(guard) & 1u) == 0u) {
        guard |= 1u;
        net::Construct_79ba30(&LobbyRegistry());
        runtime::ExitRegistry::RegisterAtExit(
            [] { net::Destroy_79b9c0(&LobbyRegistry()); });
    }
    return &LobbyRegistry();
}

}  // namespace nfs::sweep13

NFS_BIND_CODE(0x0079bac0, nfs::sweep13::GetSingleton_79bac0);
NFS_DIAGNOSTIC_CODE(0x0079bac0, nfs::sweep13::GetSingleton_79bac0);
NFS_BIND_CODE(0x0079b9c0, nfs::net::Destroy_79b9c0);
NFS_DIAGNOSTIC_CODE(0x0079b9c0, nfs::net::Destroy_79b9c0);
NFS_BIND_CODE(0x0079ba30, nfs::net::Construct_79ba30);
NFS_DIAGNOSTIC_CODE(0x0079ba30, nfs::net::Construct_79ba30);
