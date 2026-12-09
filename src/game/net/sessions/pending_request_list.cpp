#include "game/net/sessions/pending_request.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/memory/runtime_memory.h"
#include "core/field.h"
#include "core/hook.h"

namespace nfs::net {
void NFS_THISCALL Release_7900a0(void* self);
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
void* Head(void* owner) {
    return static_cast<unsigned char*>(owner) + 0x30;
}

// The allocator takes the size and ignores the second incoming word.
using AllocateNodeFn = void*(unsigned bytes, unsigned ignored);
using BuildNodeFn = void* NFS_THISCALL(void* storage, unsigned tag,
    const void* payload, int kind, unsigned callback, void* context,
    unsigned first, unsigned second);

void LinkBuiltRequest(void* ring, void* built, bool atHead) {
    if (atHead) {
        void* const head = At<void* volatile>(ring, 0x0);
        At<void* volatile>(ring, 0x0) = built;
        At<void* volatile>(head, 0x4) = built;
        At<void* volatile>(built, 0x4) = ring;
        At<void* volatile>(built, 0x0) = head;
    } else {
        void* const tail = At<void* volatile>(ring, 0x4);
        At<void* volatile>(tail, 0x0) = built;
        At<void* volatile>(ring, 0x4) = built;
        At<void* volatile>(built, 0x4) = tail;
        At<void* volatile>(built, 0x0) = ring;
    }
}

using ReleaseCacheFn = void NFS_THISCALL(void*);

// Both callers capture the adjacent links before entering the node destructor.
void UnlinkAndRelease(void* node, void* previous, void* next) {
    ::nfs::StoreWord<void*>(previous, 0x0, next);
    ::nfs::StoreWord<void*>(next, 0x4, previous);
    ::nfs::net::PendingRequest::ReleasePayload(node);
    ::nfs::memory::runtime::Release(node);
}
} // namespace

// The owner and links are borrowed. Only removed nodes pass to the original
// destructor/free policy; the cache-removal operation owns its own unlink.
struct PendingRequestList::Cancellation {
    void* owner;
    unsigned group;

    bool RemoveHandle(unsigned handle) {
        void* const cached = At<void*>(owner, 0x40);
        if (cached != nullptr && At<unsigned>(cached, 0x20) == handle) {
            group = At<unsigned>(cached, 0x24);
            ::nfs::Named<ReleaseCacheFn>(&::nfs::net::Release_7900a0)(owner);
        } else {
            void* const head = Head(owner);
            void* node = At<void*>(head, 0x0);
            for (;;) {
                if (node == head) {
                    return false;
                }
                if (At<unsigned>(node, 0x20) == handle) {
                    break;
                }
                node = At<void*>(node, 0x0);
            }
            void* const previous = At<void*>(node, 0x4);
            void* const next = At<void*>(node, 0x0);
            group = At<unsigned>(node, 0x24);
            UnlinkAndRelease(node, previous, next);
        }
        return true;
    }

    void RemoveGroup() {
        void* const head = Head(owner);
        void* node = At<void*>(head, 0x0);
        while (node != head) {
            if (At<unsigned>(node, 0x24) == group) {
                void* const previous = At<void*>(node, 0x4);
                void* const next = At<void*>(node, 0x0);
                UnlinkAndRelease(node, previous, next);
                node = previous;
            }
            node = At<void*>(node, 0x0);
        }
    }
};

void NFS_THISCALL PendingRequestList::Cancel(void* owner, unsigned handle) {
    Cancellation cancellation{owner, 0};
    if (!cancellation.RemoveHandle(handle) || cancellation.group == 0) {
        return;
    }
    cancellation.RemoveGroup();
}

int NFS_THISCALL PendingRequestList::AllocateAndLink(
    void* owner, unsigned tag, const void* payload, unsigned callback,
    void* context, unsigned first, unsigned second, unsigned atHead) {
    void* const storage = ::nfs::CodeAt<AllocateNodeFn>(0x00652af0u)(0x2cu, 8u);
    if (storage == nullptr) {
        return -2;
    }

    void* const built = ::nfs::CodeAt<BuildNodeFn>(0x00790200u)(
        storage, tag, payload, At<volatile unsigned char>(owner, 0x4c),
        callback, context, first, second);
    if (built == nullptr) {
        // A normal failed build does not release the allocation.
        return -2;
    }

    // The native entry reads only this byte after the builder returns.
    const auto* const insertion =
        reinterpret_cast<const volatile unsigned char*>(&atHead);
    LinkBuiltRequest(Head(owner), built, *insertion != 0);
    return At<volatile int>(built, 0x20);
}
} // namespace nfs::net

NFS_BIND_CODE(0x00793220, nfs::net::PendingRequestList::Cancel);
NFS_DIAGNOSTIC_CODE(0x00793220, nfs::net::PendingRequestList::Cancel);

NFS_BIND_CODE(0x00793340, nfs::net::PendingRequestList::AllocateAndLink);
NFS_DIAGNOSTIC_CODE(0x00793340, nfs::net::PendingRequestList::AllocateAndLink);
