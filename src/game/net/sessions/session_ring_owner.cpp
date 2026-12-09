#include "game/net/sessions/session_ring_owner.h"
#include "game/runtime/exit_registry.h"
#include "game/memory/runtime_memory.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {

constinit SessionRingOwner activeSessionRing{};

namespace {
struct SessionRingBaseDispatch { unsigned table; };

__attribute__((naked, noipa))
SessionRingBaseDispatch* NFS_THISCALL DeleteSessionRingBase(SessionRingBaseDispatch*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(rdata_008B6890, 0x10), &memory::runtime::ReleaseUnspecified);
}

__attribute__((force_align_arg_pointer))
int InitializeSessionRing() {
    SessionRingOwner::Global()->Construct();
    return runtime::ExitRegistry::RegisterAtExit(&SessionRingOwner::ReleaseGlobalAtExit);
}

}  // namespace

SessionRingOwner* SessionRingOwner::Global() {
    return OpaqueAt<SessionRingOwner>(GlobalAddress());
}

SessionRingOwner* SessionRingOwner::Construct() {
    table = NFS_AT(rdata_008B6CE8, 0x14);
    unk_04 = 0;
    head.next = &head;
    head.previous = &head;
    unk_10 = 0;
    unk_11 = 0;
    unk_12 = 0;
    return this;
}

// Keep the aligned frame until the destructor has returned.
__attribute__((force_align_arg_pointer, optimize("no-optimize-sibling-calls")))
void SessionRingOwner::ReleaseGlobalAtExit() {
    Global()->Destroy();
}

SessionRingNode* SessionRingOwner::Destroy() {
    table = NFS_AT(rdata_008B6CE8, 0x14);
    SessionRingNode* const sentinel = &head;
    for (SessionRingNode* node = sentinel->next; node != sentinel;
         node = sentinel->next) {
        SessionRingNode* const next = node->next;
        SessionRingNode* const previous = node->previous;
        previous->next = next;
        next->previous = previous;
        memory::runtime::Release(node);
    }
    table = NFS_AT(rdata_008B6890, 0x10);
    // Native leaves the final empty-ring comparison's head in EAX.
    return sentinel;
}

SessionRingOwner* SessionRingOwner::Delete(const volatile unsigned& originalFlags) {
    Destroy();
    // Native tests its incoming flag cell after the destructor returns.
    if ((originalFlags & 1u) != 0) memory::runtime::Release(this);
    return this;
}

__attribute__((force_align_arg_pointer))
SessionRingNode* NFS_THISCALL SessionRingOwner::DestroyEntry(void* self) {
    return static_cast<SessionRingOwner*>(self)->Destroy();
}

__attribute__((force_align_arg_pointer))
SessionRingOwner* NFS_THISCALL SessionRingOwner::DeleteEntry(void* self,
                                                         unsigned flags) {
    return static_cast<SessionRingOwner*>(self)->Delete(flags);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x007929b0, nfs::net::SessionRingOwner::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x007929b0, nfs::net::SessionRingOwner::DestroyEntry);
NFS_BIND_CODE(0x00794770, nfs::net::SessionRingOwner::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00794770, nfs::net::SessionRingOwner::DeleteEntry);
NFS_BIND_CODE(0x0078fc70, nfs::net::DeleteSessionRingBase);
NFS_DIAGNOSTIC_CODE(0x0078fc70, nfs::net::DeleteSessionRingBase);

NFS_BIND_CODE(0x0088d950, nfs::net::InitializeSessionRing);
NFS_DIAGNOSTIC_CODE(0x0088d950, nfs::net::InitializeSessionRing);
