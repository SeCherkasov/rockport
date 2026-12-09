#pragma once
#include <cstddef>
namespace nfs::net {
struct QueueRequestArguments;
struct QueueSendArguments;
struct QueueDispatchArguments;
struct QueueHandlerArguments;
struct QueueResetArguments;
struct QueueCreationArguments;
// Borrowed response prefix read by connection completion; no ownership of text.
struct __attribute__((packed, may_alias)) SessionConnectionResponse {
    unsigned char unk_0000[12];
    volatile unsigned status;
    const char* volatile text;
};
static_assert(offsetof(SessionConnectionResponse, status) == 12 &&
    offsetof(SessionConnectionResponse, text) == 16 && sizeof(SessionConnectionResponse) == 20);
// Observed session prefix through its request queue and ordering counter, not a complete session.
struct __attribute__((packed, may_alias)) SessionRequestQueue {
    struct __attribute__((packed, may_alias)) Record {
        volatile unsigned serial;
        volatile unsigned code;
        volatile unsigned tick;
        volatile int stamp;
        volatile unsigned callback;
        volatile unsigned context;
    };
    volatile unsigned endpoint;
    struct __attribute__((packed, may_alias)) HandlerSlot {
        volatile int kind;
        volatile unsigned callback;
        volatile unsigned context;
    };
    void* volatile table;
    volatile unsigned connectionState;
    unsigned char unk_000c[8];
    volatile unsigned connectionDeadline;
    volatile unsigned deadlineLastRun;
    volatile unsigned unk_001c;
    volatile unsigned unk_0020;
    volatile unsigned unk_0024;
    volatile unsigned pendingRecordCursor;
    volatile unsigned unk_002c;
    volatile unsigned unk_0030;
    volatile unsigned unk_0034;
    unsigned char sharedSecret[0x10];
    char versionFields[0x100];
    char authenticationText[0x200];
    char personaText[0x200];
    char digestText[0x40];
    char connectionText[0x1004];
    char authenticatedName[0x14];
    volatile unsigned unk_15a0[0x91];
    unsigned char unk_17e4[0x58];
    volatile unsigned address;
    unsigned char unk_1840[0x48];
    volatile unsigned hostAddress;
    volatile unsigned localAddress;
    volatile unsigned moreResponses;
    volatile unsigned channelId;
    volatile unsigned snapshotPending;
    volatile unsigned availableSlots;
    HandlerSlot handlers[32];
    Record records[32];
    volatile int count;
    volatile unsigned unk_1d24;
    void* volatile unk_1d28;
    void* volatile unk_1d2c;
    volatile unsigned serial;
    volatile unsigned nextStamp;
    // The native allocation is larger than this observed prefix; Create owns
    // initialization of that allocation and returns null only on witnessed failures.
    __attribute__((naked, noipa)) static SessionRequestQueue* Create(
        const char* version, void* first, void* second);
    // Reset always returns zero in EAX after teardown. Public reason/detail cells
    // remain borrowed until the notification has captured them in native order.
    __attribute__((naked, noipa)) static int Reset(
        SessionRequestQueue* session, unsigned reason, unsigned detail);
    __attribute__((naked, noipa)) static int ResetReason(
        SessionRequestQueue* session, unsigned reason);
    // Native entry at 841160: ESI owner, two public stack words, RET0.
    __attribute__((naked, noipa)) static int ResetNative(unsigned reason, unsigned detail);
    // Close the whole observed session and release its allocation; cdecl1/void.
    __attribute__((noipa, force_align_arg_pointer))
    static void Close(SessionRequestQueue* session);
    // Retry callback retains the ignored first word of its cdecl3 packet.
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned OnRetryTimer(void* ignored, unsigned value, SessionRequestQueue* session);
    // The legacy entry receives the session in EAX, with RET0.
    __attribute__((regparm(3), noipa, force_align_arg_pointer))
    static void ScheduleRetry(SessionRequestQueue* session);
    // Drain endpoint messages, update connection/persona state and notify watchers.
    __attribute__((noipa, force_align_arg_pointer))
    static void PumpMessages(SessionRequestQueue* session);
    // Restart the endpoint query, then publish its connection deadline.
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned RestartConnection(SessionRequestQueue* session);
    // Compensate for a stalled clock and notify expired connection/peer limits.
    __attribute__((noipa, force_align_arg_pointer))
    static void CheckConnectionDeadlines(SessionRequestQueue* session, unsigned now);
    // Native840480: ESI owner; native841510: EAX owner/EDI clock; RET0.
    __attribute__((naked, noipa)) static unsigned RestartConnectionNative();
    __attribute__((naked, noipa)) static void CheckConnectionDeadlinesNative();
    // Refresh one pending record count, then advance the callback-visible cursor.
    __attribute__((noipa, force_align_arg_pointer))
    static void PumpPendingRecords(SessionRequestQueue* session);
    // Native840310 receives the owner in EDI, with no public stack words.
    __attribute__((naked, noipa)) static void PumpPendingRecordsNative();
    // Request callback: cdecl3/void; context is unused by this completion.
    __attribute__((noipa, force_align_arg_pointer))
    static void DeliverConnectionResponse(SessionRequestQueue* session,
        const SessionConnectionResponse* response, void* context);
    // cdecl6/full physical EAX; typed callers use kinds0..5. Invalid native
    // kinds retain incoming EAX rather than defining an ordinary C++ result.
    __attribute__((naked, noipa)) static unsigned Dispatch(
        SessionRequestQueue* session, unsigned first, int kind,
        unsigned tag, unsigned status, unsigned payload);
    // Registration publishes kind/callback/context from their late public cells.
    __attribute__((naked, noipa)) static int RegisterHandler(
        SessionRequestQueue* session, unsigned kind, unsigned callback, unsigned context);
    __attribute__((noipa, force_align_arg_pointer))
    static int ReleaseHandler(SessionRequestQueue* session, unsigned key);
    // Native841080 consumes EAX-key/ECX-owner; its EDX word is unused.
    __attribute__((regparm(3), noipa, force_align_arg_pointer))
    static int ReleaseHandlerNative(unsigned key, unsigned unused, SessionRequestQueue* session);
    // Handler keys release their slot; positive serials only cancel callbacks.
    __attribute__((noipa, force_align_arg_pointer))
    static int Cancel(SessionRequestQueue* session, int token);
    // 8406C0 accepts a native cdecl3 callback address. Callback result types
    // differ, and the immediate reply path discards the returned register.
    enum class ReplyTarget : unsigned { None = 0u };
    template <class Result, class Sender, class Message, class Context>
    static ReplyTarget ReplyWith(Result (*callback)(Sender, Message, Context)) {
        return static_cast<ReplyTarget>(reinterpret_cast<unsigned>(callback));
    }
    __attribute__((noipa, force_align_arg_pointer))
    static int SendRequest(SessionRequestQueue* session, unsigned code,
                           const char* text, ReplyTarget callback, void* context);
    // cdecl4/full send reply; borrows public words for late code/text reads.
    __attribute__((naked, noipa)) static int StampAndSend(
        SessionRequestQueue* session, unsigned code, const char* text, unsigned serial);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned* Enqueue(void* session, unsigned code, unsigned callback, unsigned context);
    __attribute__((noipa, force_align_arg_pointer)) static int Claim(void* session, unsigned* out, unsigned code);
    __attribute__((noipa, force_align_arg_pointer)) static int Drain(void* session);
    __attribute__((naked)) static unsigned* EnqueueNative(unsigned code, unsigned callback, unsigned context);
    __attribute__((naked)) static int ClaimNative(unsigned code);
    __attribute__((naked)) static int DrainNative();
private:
    __attribute__((noipa, force_align_arg_pointer))
    static SessionRequestQueue* CreateBorrowed(const QueueCreationArguments*);
    __attribute__((noipa, force_align_arg_pointer))
    static int ResetBorrowed(SessionRequestQueue*, const QueueResetArguments*);
    __attribute__((noipa, force_align_arg_pointer))
    static int RegisterHandlerBorrowed(const QueueHandlerArguments*);
    __attribute__((noipa, force_align_arg_pointer))
    static unsigned DispatchBorrowed(const QueueDispatchArguments*, unsigned incomingEax);
    __attribute__((noipa, force_align_arg_pointer))
    static int StampAndSendBorrowed(const QueueSendArguments*);
    Record* Slot(unsigned index);
    __attribute__((noipa, force_align_arg_pointer)) static unsigned* EnqueueBorrowed(SessionRequestQueue* self, const QueueRequestArguments* arguments);
    __attribute__((noipa, force_align_arg_pointer)) static int ClaimBorrowed(unsigned* out, SessionRequestQueue* self, const volatile unsigned* wanted);
};
static_assert(offsetof(SessionRequestQueue, table) == 4 &&
    offsetof(SessionRequestQueue, connectionState) == 8 &&
    offsetof(SessionRequestQueue, connectionDeadline) == 0x14 &&
    offsetof(SessionRequestQueue, deadlineLastRun) == 0x18 &&
    offsetof(SessionRequestQueue, unk_001c) == 0x1c &&
    offsetof(SessionRequestQueue, unk_0020) == 0x20 &&
    offsetof(SessionRequestQueue, unk_0024) == 0x24 &&
    offsetof(SessionRequestQueue, pendingRecordCursor) == 0x28 &&
    offsetof(SessionRequestQueue, unk_15a0) == 0x15a0 &&
    offsetof(SessionRequestQueue, unk_1d24) == 0x1d24);
static_assert(offsetof(SessionRequestQueue, unk_002c) == 0x2c &&
    offsetof(SessionRequestQueue, unk_0030) == 0x30 &&
    offsetof(SessionRequestQueue, unk_0034) == 0x34 &&
    offsetof(SessionRequestQueue, versionFields) == 0x48 &&
    offsetof(SessionRequestQueue, unk_1d28) == 0x1d28 &&
    offsetof(SessionRequestQueue, unk_1d2c) == 0x1d2c);
static_assert(offsetof(SessionRequestQueue, sharedSecret) == 0x38 &&
    offsetof(SessionRequestQueue, authenticationText) == 0x148 &&
    offsetof(SessionRequestQueue, personaText) == 0x348 &&
    offsetof(SessionRequestQueue, digestText) == 0x548 &&
    offsetof(SessionRequestQueue, authenticatedName) == 0x158c &&
    offsetof(SessionRequestQueue, address) == 0x183c &&
    offsetof(SessionRequestQueue, hostAddress) == 0x1888 &&
    offsetof(SessionRequestQueue, localAddress) == 0x188c &&
    offsetof(SessionRequestQueue, moreResponses) == 0x1890 &&
    offsetof(SessionRequestQueue, channelId) == 0x1894 &&
    offsetof(SessionRequestQueue, snapshotPending) == 0x1898 &&
    offsetof(SessionRequestQueue, availableSlots) == 0x189c);
static_assert(offsetof(SessionRequestQueue, connectionText) == 0x588 &&
    sizeof(SessionRequestQueue::connectionText) == 0x1004);
static_assert(sizeof(SessionRequestQueue::HandlerSlot) == 12 &&
    offsetof(SessionRequestQueue, handlers) == 0x18a0);
static_assert(sizeof(SessionRequestQueue::Record) == 24 &&
    offsetof(SessionRequestQueue::Record, stamp) == 12 &&
    offsetof(SessionRequestQueue::Record, callback) == 16);
static_assert(offsetof(SessionRequestQueue, records) == 0x1a20 &&
    offsetof(SessionRequestQueue, count) == 0x1d20 &&
    offsetof(SessionRequestQueue, serial) == 0x1d30 &&
    offsetof(SessionRequestQueue, nextStamp) == 0x1d34 && sizeof(SessionRequestQueue) == 0x1d38);
}  // namespace nfs::net
