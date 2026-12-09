#include "game/net/platform/network_clock.h"
#include "game/memory/allocation/heap.h"
#include "game/net/sessions/session_once_subscription.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::net {
void* Alloc_78af00(unsigned size);
struct __attribute__((packed, may_alias)) OnceSubscriptionArguments {
    volatile unsigned kind;
    volatile unsigned callback;
    volatile unsigned context;
};
static_assert(sizeof(OnceSubscriptionArguments) == 12);
namespace {
// Free has a void semantic API. Capture only the native full physical EAX
// forwarded by this callback, without inventing an integer-return Free typedef.
__attribute__((naked, noipa)) unsigned FreeHeldSubscription(
        SessionOnceSubscription*, unsigned) {
    asm volatile("mov 4(%%esp),%%edx\n\t"
        "mov 8(%%esp),%%eax\n\t"
        "sub $8,%%esp\n\t.cfi_adjust_cfa_offset 8\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[release]\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [release] "i" (&::nfs::memory::HeapFree) : "memory", "cc");
}
}
// 841010: allocation, ordered context initialization, then handler publication.
int SessionOnceSubscription::CreateBorrowed(SessionRequestQueue* session,
        const OnceSubscriptionArguments* arguments) {
    auto* const subscription = static_cast<SessionOnceSubscription*>(Alloc_78af00(0x18));
    if (subscription == nullptr) return -1;

    const unsigned callback = arguments->callback;
    subscription->key = 0;
    subscription->tag = 0;
    subscription->tick = 0;
    subscription->unk_0c = 0;
    subscription->callback = 0;
    subscription->context = 0;
    const unsigned context = arguments->context;
    subscription->tag = 0x6f6e6365u;  // 'once'
    subscription->callback = callback;
    subscription->context = context;

    const unsigned endpoint = session->endpoint;
    const unsigned tick = ReadEndpointClock(endpoint);
    const unsigned kind = arguments->kind;
    subscription->tick = tick;
    const int key = SessionRequestQueue::RegisterHandler(
        session, kind, reinterpret_cast<unsigned>(&SessionOnceSubscription::Complete),
        reinterpret_cast<unsigned>(subscription));
    subscription->key = key;
    // Native leaves the allocation in place even if registration returns -1.
    return key;
}
int SessionOnceSubscription::Create(SessionRequestQueue*, unsigned, unsigned, unsigned) {
    asm volatile("mov 4(%%esp),%%edx\n\tlea 8(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&SessionOnceSubscription::CreateBorrowed) : "memory", "cc");
}
int SessionOnceSubscription::CreateNative(unsigned, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&SessionOnceSubscription::CreateBorrowed) : "memory", "cc");
}
// 840FC0: notify first, detach the freshly selected slot, then free this context.
unsigned SessionOnceSubscription::Complete(SessionRequestQueue* session,
        unsigned* event, SessionOnceSubscription* subscription) {
    SessionRequestQueue* const heldSession = session;
    SessionOnceSubscription* const heldSubscription = subscription;
    const unsigned context = heldSubscription->context;
    const unsigned callback = heldSubscription->callback;
    using Callback = void(void*, unsigned*, void*);
    reinterpret_cast<Callback*>(callback)(heldSession, event,
                                         reinterpret_cast<void*>(context));

    const unsigned index = static_cast<unsigned>(heldSubscription->key) & 0xffffefffu;
    unsigned physicalSeed = index;
    if (__builtin_bit_cast(int, index) >= 0 && index < 32) {
        auto& slot = heldSession->handlers[index];
        const int kind = slot.kind;
        // Native EAX before Free is the public slot address, even if already free.
        physicalSeed = reinterpret_cast<unsigned>(&slot.kind);
        if (kind != -1) slot.kind = -1;
    }
    // Cancel/ReleaseHandler would free a fresh slot.context rather than this held
    // record, and would skip Free for an invalid key; neither is equivalent here.
    return FreeHeldSubscription(heldSubscription, physicalSeed);
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00841010, nfs::net::SessionOnceSubscription::CreateNative);
NFS_DIAGNOSTIC_CODE(0x00841010, nfs::net::SessionOnceSubscription::CreateNative);
NFS_BIND_CODE(0x00840fc0, nfs::net::SessionOnceSubscription::Complete);
NFS_DIAGNOSTIC_CODE(0x00840fc0, nfs::net::SessionOnceSubscription::Complete);
