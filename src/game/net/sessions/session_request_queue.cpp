#include "game/string/byte_string.h"
#include "game/net/platform/network_clock.h"
#include "game/net/link/outgoing_message_stream.h"
#include "game/memory/allocation/heap.h"
#include "game/net/sessions/session_channel_slots.h"
#include "game/net/sessions/session_request_queue.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::net {
struct __attribute__((packed, may_alias)) QueueRequestArguments {
    volatile unsigned code;
    volatile unsigned callback;
    volatile unsigned context;
};
static_assert(sizeof(QueueRequestArguments) == 12);
namespace {
struct __attribute__((packed, may_alias)) Word { volatile unsigned value; };
unsigned ReadWord(void* base, unsigned index) {
    return reinterpret_cast<Word*>(reinterpret_cast<unsigned>(base) + index * 4u)->value;
}
void WriteWord(void* base, unsigned index, unsigned value) {
    reinterpret_cast<Word*>(reinterpret_cast<unsigned>(base) + index * 4u)->value = value;
}
void ClearWords(void* record) {
    for (unsigned i = 0; i != 6; ++i) WriteWord(record, i, 0);
}
int Previous(int value) { return static_cast<int>(static_cast<unsigned>(value) - 1u); }
}
SessionRequestQueue::Record* SessionRequestQueue::Slot(unsigned index) {
    // Native address arithmetic wraps even for a malformed negative count.
    return reinterpret_cast<Record*>(reinterpret_cast<unsigned>(this) + 0x1a20u + index * 24u);
}
// 840050: count publication and the original argument-cell reads precede Tick.
unsigned* SessionRequestQueue::EnqueueBorrowed(SessionRequestQueue* self,
        const QueueRequestArguments* arguments) {
    const int count = self->count;
    if (count >= 32) return nullptr;
    self->count = static_cast<int>(static_cast<unsigned>(count) + 1u);
    Record* const slot = self->Slot(static_cast<unsigned>(count));
    const unsigned code = arguments->code;
    ClearWords(slot);
    const unsigned callback = arguments->callback;
    const unsigned context = arguments->context;
    slot->code = code;
    slot->callback = callback;
    slot->context = context;
    const unsigned endpoint = self->endpoint;
    const unsigned tick = ReadEndpointClock(endpoint);
    slot->tick = tick;
    const unsigned serial = self->serial;
    slot->serial = serial;
    const unsigned next = self->serial;
    self->serial = next + 1u;
    slot->stamp = -1;
    return reinterpret_cast<unsigned*>(reinterpret_cast<unsigned>(slot));
}
unsigned* SessionRequestQueue::Enqueue(void* session, unsigned code,
        unsigned callback, unsigned context) {
    QueueRequestArguments arguments{code, callback, context};
    return EnqueueBorrowed(static_cast<SessionRequestQueue*>(session), &arguments);
}
// 8400D0: out may alias queue state or the original wanted-code argument cell.
int SessionRequestQueue::ClaimBorrowed(unsigned* out, SessionRequestQueue* self,
        const volatile unsigned* wanted) {
    ClearWords(out);
    const int initial = self->count;
    if (initial != 0) {
        unsigned chosen = 0;
        int lowest = 0x7fffffff;
        if (initial > 0) {
            unsigned i = 0;
            int count = initial;
            do {
                const int stamp = self->Slot(i)->stamp;
                if (stamp < lowest && stamp != -1) { lowest = stamp; chosen = i; }
                count = self->count;
                ++i;
            } while (static_cast<int>(i) < count);
        }
        Record* slot = self->Slot(chosen);
        const unsigned present = slot->code;
        const unsigned code = *wanted;
        if (present == code || code == 0x44515545u) {
            for (unsigned word = 0; word != 6; ++word) {
                const unsigned value = ReadWord(slot, word);
                WriteWord(out, word, value);
            }
            int last = Previous(self->count);
            while (static_cast<int>(chosen) < last) {
                Record* const next = self->Slot(chosen + 1u);
                for (unsigned word = 0; word != 4; ++word) {
                    const unsigned value = ReadWord(next, word);
                    WriteWord(slot, word, value);
                }
                const unsigned callback = ReadWord(next, 4);
                const unsigned context = ReadWord(next, 5);
                WriteWord(slot, 4, callback);
                WriteWord(slot, 5, context);
                const int count = self->count;
                ++chosen;
                slot = self->Slot(chosen);
                last = Previous(count);
            }
            ClearWords(slot);
            self->count = Previous(self->count);
        }
    }
    const int remaining = self->count;
    return remaining != 0 ? 1 : 0;
}
int SessionRequestQueue::Claim(void* session, unsigned* out, unsigned code) {
    volatile unsigned wanted = code;
    return ClaimBorrowed(out, static_cast<SessionRequestQueue*>(session), &wanted);
}
int SessionRequestQueue::Drain(void* session) {
    unsigned record[6];
    volatile unsigned wanted = 0x44515545u;
    int left;
    do {
        left = ClaimBorrowed(record, static_cast<SessionRequestQueue*>(session), &wanted);
    } while (left != 0);
    return left;
}
// EDI is the held owner; borrow its three actual incoming argument cells.
unsigned* SessionRequestQueue::EnqueueNative([[maybe_unused]] unsigned code,
        [[maybe_unused]] unsigned callback, [[maybe_unused]] unsigned context) {
    asm volatile("lea 4(%%esp),%%ecx\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&SessionRequestQueue::EnqueueBorrowed) : "memory", "cc");
}
// EAX is out, EDI is the owner; wanted remains the original S4 cell.
int SessionRequestQueue::ClaimNative([[maybe_unused]] unsigned code) {
    asm volatile("lea 4(%%esp),%%ecx\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [body] "i" (&SessionRequestQueue::ClaimBorrowed) : "memory", "cc");
}
int SessionRequestQueue::DrainNative() {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SessionRequestQueue::Drain) : "memory", "cc");
}
// The native stamps before loading the remaining public send words: a malformed
// queue can alias them, so the four actual homes stay borrowed through this stage.
struct __attribute__((packed, may_alias)) QueueSendArguments {
    SessionRequestQueue* volatile session;
    volatile unsigned code;
    const char* volatile text;
    volatile unsigned serial;
};
static_assert(sizeof(QueueSendArguments) == 16);

int SessionRequestQueue::StampAndSendBorrowed(const QueueSendArguments* arguments) {
    SessionRequestQueue* const self = arguments->session;
    unsigned index = 0;
    if (self->count > 0) {
        const unsigned wanted = arguments->serial;
        while (self->Slot(index)->serial != wanted) {
            const int count = self->count;
            ++index;
            if (__builtin_bit_cast(int, index) >= count) break;
        }
    }
    // Empty queues stamp slot0; an unmatched search stamps the exhausted index.
    // Slot uses raw modulo32 addressing and deliberately does not clamp either.
    const unsigned stamp = self->nextStamp;
    self->Slot(index)->stamp = __builtin_bit_cast(int, stamp);
    const unsigned next = self->nextStamp;
    const char* const text = arguments->text;
    const unsigned code = arguments->code;
    self->nextStamp = next + 1u;
    const unsigned endpoint = self->endpoint;
    return OutgoingMessageStream::Append(reinterpret_cast<OutgoingMessageStream*>(endpoint), code, 0, text, -1);
}

int SessionRequestQueue::StampAndSend(SessionRequestQueue*, unsigned,
                                      const char*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SessionRequestQueue::StampAndSendBorrowed) : "memory", "cc");
}
// 8405D0 routes one shared event through the fixed handler table. Each callback
// may edit both the event and later slots; only the original kind stays held.
struct __attribute__((packed, may_alias)) QueueDispatchArguments {
    SessionRequestQueue* volatile session;
    volatile unsigned first;
    volatile int kind;
    volatile unsigned tag;
    volatile unsigned status;
    volatile unsigned payload;
};
static_assert(sizeof(QueueDispatchArguments) == 24);
namespace {
// The callbacks have a proved cdecl3 packet, but no semantic return typedef.
// Capture their physical EAX, seeded with the preceding reply as in the native.
__attribute__((naked, noipa)) unsigned InvokeSessionHandler(
        unsigned, SessionRequestQueue*, unsigned*, unsigned, unsigned) {
    asm volatile("mov 4(%%esp),%%eax\n\t"
        "mov 16(%%esp),%%ecx\n\t"
        "mov 12(%%esp),%%edx\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 16(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call *32(%%esp)\n\t"
        "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        ::: "memory", "cc");
}
}
unsigned SessionRequestQueue::DispatchBorrowed(
        const QueueDispatchArguments* arguments, unsigned incomingEax) {
    const int kind = arguments->kind;
    if (kind < 0 || kind >= 6) return incomingEax;

    // All six public words are consumed before the first callback, in the
    // witnessed order. This is not a claim about native private scratch homes.
    const unsigned first = arguments->first;
    const unsigned tag = arguments->tag;
    const unsigned status = arguments->status;
    SessionRequestQueue* const self = arguments->session;
    unsigned reply = arguments->payload;
    unsigned event[6] = {first, static_cast<unsigned>(kind), tag, status, reply, 0};

    for (unsigned i = 0; i != 32; ++i) {
        HandlerSlot& slot = self->handlers[i];
        if (slot.kind == kind) {
            const unsigned context = slot.context;
            const unsigned callback = slot.callback;
            reply = InvokeSessionHandler(reply, self, event, context, callback);
        }
    }
    return reply;
}
unsigned SessionRequestQueue::Dispatch(SessionRequestQueue*, unsigned, int,
                                        unsigned, unsigned, unsigned) {
    asm volatile("push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "lea 8(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&SessionRequestQueue::DispatchBorrowed) : "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00840050, nfs::net::SessionRequestQueue::EnqueueNative);
NFS_DIAGNOSTIC_CODE(0x00840050, nfs::net::SessionRequestQueue::EnqueueNative);
NFS_BIND_CODE(0x008400d0, nfs::net::SessionRequestQueue::ClaimNative);
NFS_DIAGNOSTIC_CODE(0x008400d0, nfs::net::SessionRequestQueue::ClaimNative);
NFS_BIND_CODE(0x008401f0, nfs::net::SessionRequestQueue::DrainNative);
NFS_DIAGNOSTIC_CODE(0x008401f0, nfs::net::SessionRequestQueue::DrainNative);

NFS_BIND_CODE(0x00840650, nfs::net::SessionRequestQueue::StampAndSend);
NFS_DIAGNOSTIC_CODE(0x00840650, nfs::net::SessionRequestQueue::StampAndSend);

NFS_BIND_CODE(0x008405d0, nfs::net::SessionRequestQueue::Dispatch);
NFS_DIAGNOSTIC_CODE(0x008405d0, nfs::net::SessionRequestQueue::Dispatch);

namespace nfs::net {
// 8414B0 distinguishes handler keys before applying the queue-serial policy.
int SessionRequestQueue::Cancel(SessionRequestQueue* self, int token) {
    const unsigned key = static_cast<unsigned>(token);
    if ((key & 0x1000u) != 0) return ReleaseHandler(self, key);
    if (token <= 0 || self->count <= 0) return 0;

    int answer = 0;
    unsigned index = 0;
    do {
        Record* const request = self->Slot(index);
        if (request->serial == key) {
            request->callback = 0;
            answer = 1;
        }
        const int count = self->count;
        ++index;
        // Preserve native modulo32 INC followed by a signed count comparison.
        // Slot also wraps its byte arithmetic rather than assuming count<=32.
        if (__builtin_bit_cast(int, index) >= count) break;
    } while (true);
    return answer;
}
}  // namespace nfs::net
NFS_BIND_CODE(0x008414b0, nfs::net::SessionRequestQueue::Cancel);
NFS_DIAGNOSTIC_CODE(0x008414b0, nfs::net::SessionRequestQueue::Cancel);

namespace nfs::net {
struct __attribute__((packed, may_alias)) QueueHandlerArguments {
    SessionRequestQueue* volatile session;
    volatile unsigned kind;
    volatile unsigned callback;
    volatile unsigned context;
};
static_assert(sizeof(QueueHandlerArguments) == 16);

// 840530: find the first free slot before consuming the remaining public words.
int SessionRequestQueue::RegisterHandlerBorrowed(const QueueHandlerArguments* arguments) {
    SessionRequestQueue* const self = arguments->session;
    unsigned index = 0;
    while (self->handlers[index].kind != -1) {
        if (++index == 32) return -1;
    }

    HandlerSlot& slot = self->handlers[index];
    const unsigned kind = arguments->kind;
    slot.kind = __builtin_bit_cast(int, kind);
    const unsigned callback = arguments->callback;
    slot.callback = callback;
    const unsigned context = arguments->context;
    slot.context = context;
    return static_cast<int>(index | 0x1000u);
}
int SessionRequestQueue::RegisterHandler(SessionRequestQueue*, unsigned,
                                         unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: [body] "i" (&SessionRequestQueue::RegisterHandlerBorrowed) : "memory", "cc");
}

// 841080: publish the free marker before releasing the held context. The callback
// and context words stay unchanged, including when an already-free slot is passed.
int SessionRequestQueue::ReleaseHandler(SessionRequestQueue* self, unsigned key) {
    const unsigned index = key & 0xffffefffu;
    if (__builtin_bit_cast(int, index) < 0 || index >= 32) return 0;
    HandlerSlot& slot = self->handlers[index];
    const unsigned context = slot.context;
    if (slot.kind != -1) slot.kind = -1;
    ::nfs::memory::HeapFree(reinterpret_cast<void*>(context));
    return 1;
}
int SessionRequestQueue::ReleaseHandlerNative(unsigned key, unsigned,
                                              SessionRequestQueue* self) {
    return ReleaseHandler(self, key);
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00840530, nfs::net::SessionRequestQueue::RegisterHandler);
NFS_DIAGNOSTIC_CODE(0x00840530, nfs::net::SessionRequestQueue::RegisterHandler);
NFS_BIND_CODE(0x00841080, nfs::net::SessionRequestQueue::ReleaseHandlerNative);
NFS_DIAGNOSTIC_CODE(0x00841080, nfs::net::SessionRequestQueue::ReleaseHandlerNative);

namespace nfs::net {
// 8410D0 completes the queued connection request before notifying its watchers.
void SessionRequestQueue::DeliverConnectionResponse(SessionRequestQueue* self,
        const SessionConnectionResponse* response, [[maybe_unused]] void* context) {
    // Only the new7 status publishes text. Capture it before the copy callback:
    // the response may overlap the destination, and is not read again afterward.
    if (response->status == 0x6e657737u) {
        const char* const text = response->text;
        ::nfs::str::bytes::CopyTerminated(self->connectionText,
                                     sizeof(self->connectionText), text);
    }

    // Dispatch holds one mutable six-word event across all matching slots and
    // reloads each context and target after earlier callbacks have returned.
    // The request pump consumes this completion as void, including its reply.
    (void)Dispatch(self, 0, 3, 0x636f6e6eu, 0, 0);
}
}  // namespace nfs::net
NFS_BIND_CODE(0x008410d0, nfs::net::SessionRequestQueue::DeliverConnectionResponse);
NFS_DIAGNOSTIC_CODE(0x008410d0, nfs::net::SessionRequestQueue::DeliverConnectionResponse);

namespace nfs::sweep49 {
void Release_8443d0(void* table);
}
namespace nfs::net {
void Destroy_8519a0(void* record);

void SessionRequestQueue::Close(SessionRequestQueue* self) {
    // Announce termination before releasing resources.
    (void)ResetReason(self, 0x7465726du);

    // Channel destruction may call back into the session. The table must be
    // captured after it returns, not held from before the termination notice.
    (void)SessionChannelSlots::Destroy(self);
    void* const table = self->table;
    if (table != nullptr) ::nfs::sweep49::Release_8443d0(table);

    // Table cleanup may replace the endpoint too. Release the fresh endpoint
    // before freeing the held session, without introducing extra field clears.
    const unsigned endpoint = self->endpoint;
    Destroy_8519a0(reinterpret_cast<void*>(endpoint));
    ::nfs::memory::HeapFree(self);
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00841970, nfs::net::SessionRequestQueue::Close);
NFS_DIAGNOSTIC_CODE(0x00841970, nfs::net::SessionRequestQueue::Close);

namespace nfs::net {
int Reset_851aa0(void* record);
struct __attribute__((packed, may_alias)) QueueResetArguments {
    volatile unsigned reason;
    volatile unsigned detail;
};
static_assert(sizeof(QueueResetArguments) == 8);

int SessionRequestQueue::ResetBorrowed(SessionRequestQueue* self,
        const QueueResetArguments* arguments) {
    if (self->connectionState != 0x6f66666cu) {
        // The state store may alias a public word: detail precedes that store,
        // while reason is read afterward. Offline sessions read neither word.
        const unsigned detail = arguments->detail;
        self->connectionState = 0x6f66666cu;
        const unsigned reason = arguments->reason;
        (void)Dispatch(self, 0, 3, 0x64697363u, reason, detail);
    }

    // Notification callbacks may replace the endpoint and the channel table.
    const unsigned endpoint = self->endpoint;
    (void)Reset_851aa0(reinterpret_cast<void*>(endpoint));
    (void)SessionChannelSlots::Clear(self, -1);
    (void)Drain(self);

    // Keep the public reset stores in their witnessed order, followed by the
    // forward DWORD clear. Unknown field meanings remain unnamed.
    self->unk_001c = 0;
    self->unk_0024 = 0;
    self->unk_1d24 = 0;
    self->unk_0020 = 0xffffffffu;
    self->serial = 1;
    for (unsigned i = 0; i != 0x91; ++i) self->unk_15a0[i] = 0;
    return 0;
}

int SessionRequestQueue::Reset(SessionRequestQueue*, unsigned, unsigned) {
    asm volatile("lea 8(%%esp),%%eax\n\t"
        "mov 4(%%esp),%%edx\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&SessionRequestQueue::ResetBorrowed) : "memory", "cc");
}
int SessionRequestQueue::ResetNative(unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: [body] "i" (&SessionRequestQueue::ResetBorrowed) : "memory", "cc");
}
int SessionRequestQueue::ResetReason(SessionRequestQueue*, unsigned) {
    // The flat entry captures reason before self, then supplies zero detail.
    asm volatile("mov 8(%%esp),%%eax\n\t"
        "mov 4(%%esp),%%edx\n\t"
        "push $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\tadd $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\tret"
        :: [body] "i" (&SessionRequestQueue::Reset) : "memory", "cc");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00841160, nfs::net::SessionRequestQueue::ResetNative);
NFS_DIAGNOSTIC_CODE(0x00841160, nfs::net::SessionRequestQueue::ResetNative);
NFS_BIND_CODE(0x008412c0, nfs::net::SessionRequestQueue::ResetReason);
NFS_DIAGNOSTIC_CODE(0x008412c0, nfs::net::SessionRequestQueue::ResetReason);
