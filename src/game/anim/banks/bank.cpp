#include "game/anim/banks/bank_dispatch_tables.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "core/hook.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "game/anim/banks/bank.h"
#include "game/memory/runtime_memory.h"
#include "game/anim/resources/dynamic_loader.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    auto* const table = *reinterpret_cast<unsigned char* volatile*>(object);
    return *reinterpret_cast<Fn* volatile*>(table + offset);
}
using Allocate = void*(unsigned, unsigned);
using Free = void(void*, unsigned);
using CreateLoader = void* NFS_THISCALL(void*, unsigned, unsigned, int);
using Lookup = unsigned char NFS_THISCALL(void*, const char*, volatile unsigned*, volatile unsigned*);
using Assign = void NFS_THISCALL(void*, unsigned);
struct __attribute__((may_alias)) Listener { void** volatile table; unsigned volatile value; };
struct __attribute__((may_alias)) ListenerResourcePrefix {
    unsigned unknown_00;
    unsigned count;
    unsigned unknown_08;
};
using AssignResource = unsigned NFS_THISCALL(Listener*, unsigned);
using ReadResourceWord = unsigned NFS_THISCALL(const Listener*);
static_assert(offsetof(Listener, value) == 4);
static_assert(offsetof(ListenerResourcePrefix, count) == 4);
static_assert(offsetof(ListenerResourcePrefix, unknown_08) == 8);

// The bank uses a void call, while the native listener leaves the assigned word in EAX.
__attribute__((naked, noipa)) unsigned NFS_THISCALL AssignBankListenerResource(Listener*, unsigned) {
    asm volatile("mov 4(%%esp), %%eax\n\tmov %%eax, 4(%%ecx)\n\tret $4"
                 ::: "eax", "memory");
}

unsigned NFS_THISCALL ReadBankListenerCount(const Listener* listener) {
    return reinterpret_cast<const ListenerResourcePrefix*>(listener->value)->count;
}

unsigned NFS_THISCALL ReadBankListenerResourceWord08(const Listener* listener) {
    return reinterpret_cast<const ListenerResourcePrefix*>(listener->value)->unknown_08;
}

__attribute__((naked, noipa))
Listener* NFS_THISCALL DeleteBankListener(Listener*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008936E8), &memory::runtime::ReleaseUnspecified);
}
}  // namespace
int CAnimBank::Initialize(unsigned name, unsigned requestedKind) {
    volatile unsigned words[2] = {name, requestedKind};
    return InitializeArguments(words);
}
int CAnimBank::InitializeArguments(volatile unsigned* words) {
    auto* const allocate = ::nfs::anim::ReadAnimationAllocator<Allocate, true>();
    void* const raw = allocate(0x30, 0);
    const unsigned requestedKind = words[1];
    void* dynamicLoader = nullptr;
    if (raw != nullptr) dynamicLoader = CodeAt<CreateLoader>(0x004a91a0u)(raw, words[0], requestedKind, 0);
    loader = dynamicLoader;
    kind = requestedKind;
    present = 1;
    auto* const newListener = static_cast<Listener*>(::nfs::memory::runtime::Allocate(8));
    if (newListener != nullptr) {
        newListener->table = reinterpret_cast<void**>(AnimationBankDispatchTableAddress());
        newListener->value = 0;
    }
    void* const lookupLoader = loader;
    listener = newListener;
    // The lookup writes through both original argument cells.
    words[1] = 0;
    const unsigned char found = CodeAt<Lookup>(0x00491f50u)(lookupLoader,
        reinterpret_cast<const char*>(NFS_AT(rdata_00895478)), words + 1, words);
    const unsigned value = words[0];
    const unsigned resolved = found != 0 ? value : 0;
    auto* const sink = static_cast<Listener*>(listener);
    resource = resolved;
    Slot<AssignResource>(sink, 0)(sink, resolved);
    auto* const again = static_cast<Listener*>(listener);
    Slot<ReadResourceWord>(again, 4)(again);
    return 0;
}
void CAnimBank::Cleanup() {
    void* const sink = listener;
    present = 0;
    kind = 0;
    unknown10 = 0;
    unknown2c = 0;
    resource = 0;
    unknown28 = 0;
    unknown30 = 0;
    unknown34 = 0;
    if (sink != nullptr) Slot<Assign>(sink, 0x1c)(sink, 1);
    void* const value = reinterpret_cast<void*>(resource);
    if (value != nullptr) ::nfs::memory::runtime::Release(value);
    void* const dynamicLoader = loader;
    if (dynamicLoader != nullptr) {
        static_cast<DynamicAnimationLoader*>(dynamicLoader)->Cleanup();
        auto* const freeBlock = ::nfs::anim::ReadAnimationReleaser<Free, true>();
        freeBlock(dynamicLoader, 0x30);
    }
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x00448d50, nfs::anim::DeleteBankListener);
NFS_DIAGNOSTIC_CODE(0x00448d50, nfs::anim::DeleteBankListener);

NFS_BIND_CODE(0x00448cd0, nfs::anim::ReadBankListenerCount);
NFS_DIAGNOSTIC_CODE(0x00448cd0, nfs::anim::ReadBankListenerCount);
NFS_BIND_CODE(0x00448d40, nfs::anim::ReadBankListenerResourceWord08);
NFS_DIAGNOSTIC_CODE(0x00448d40, nfs::anim::ReadBankListenerResourceWord08);

NFS_BIND_CODE(0x00448cc0, nfs::anim::AssignBankListenerResource);
NFS_DIAGNOSTIC_CODE(0x00448cc0, nfs::anim::AssignBankListenerResource);
