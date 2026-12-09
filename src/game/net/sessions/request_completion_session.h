#pragma once
#include <cstddef>

namespace nfs::net {
struct LobbyRosterRecord;
// Only the response words consumed by the completion callback are described.
struct __attribute__((may_alias)) RequestResponse {
    unsigned volatile tag;
    unsigned char unknown04[4];
    int volatile result;
};
// Borrowed completion-state view of the request's opaque owner/context.
// Registration passes that same owner through to Complete's third argument;
// this does not declare an inheritance/layout relationship with ChatSession.
struct __attribute__((may_alias)) RequestCompletionSession {
    using Notification = void(void* session, int kind, int result, void* context);
    unsigned char unknown00[0x10];
    int volatile answer;
    unsigned char unknown14[0x14];
    void* volatile completionContext;
    Notification* volatile completion;
    unsigned char unknown30[0x8c];
    int volatile expectMessageAnswer;

    // cdecl three words, no formal result, caller cleanup. First word is unused.
    static void __attribute__((noipa, force_align_arg_pointer))
    Complete(void* transport, RequestResponse*, RequestCompletionSession*);
    // Native cdecl entries with explicit borrowed owner; no hidden this word.
    // Close forwards the final container pointer, the other entries full int.
    static void* __attribute__((force_align_arg_pointer)) Close(RequestCompletionSession*);
    static int __attribute__((force_align_arg_pointer)) RetireHandle(RequestCompletionSession*);
    static int __attribute__((force_align_arg_pointer)) Commit(
        RequestCompletionSession*, void* argument, int handle, const char* name, int extra);
    static int __attribute__((force_align_arg_pointer)) OpenForKey(
        RequestCompletionSession*, void* key, void* notification, void* context);
    // Explicit cdecl owner words; the four send entries return full int.
    static void __attribute__((force_align_arg_pointer)) Shutdown(RequestCompletionSession*);
    static int __attribute__((force_align_arg_pointer)) SendCheckedRequest(
        RequestCompletionSession*, void* key, void* first, void* second);
    static int __attribute__((force_align_arg_pointer)) SendRequest(
        RequestCompletionSession*, void* key, void* first, void* second);
    static int __attribute__((force_align_arg_pointer)) SendRequestPair(
        RequestCompletionSession*, void* key, void* first, void* second);
    // Five cdecl words. The optional completion is stored with its context.
    static int __attribute__((noipa, force_align_arg_pointer)) RemoveNamedRecord(
        RequestCompletionSession*, const char* name, unsigned mask, void* completion, void* context);
    static int RemoveNamedRecordEntry(RequestCompletionSession*, const char*, unsigned, void*, void*)
        __attribute__((naked, noipa));
    // Cdecl two words; the request name is reread from its original home.
    static int PublishPendingRequestsEntry(RequestCompletionSession*, const char*)
        __attribute__((naked, noipa));
    // One explicit owner and two raw 0x11C-byte records by value, cdecl.
    // Full borrowed entry pointer or zero; the raw ABI lends actual record homes.
    static void* ReconcileRosterRecords(RequestCompletionSession*, LobbyRosterRecord, LobbyRosterRecord)
        __attribute__((naked, noipa));
    // Six cdecl words; extra carries the complete native word.
    static int __attribute__((noipa, force_align_arg_pointer)) AddNamedRecord(
        RequestCompletionSession*, const char* name, unsigned mask,
        unsigned extra, void* first, void* second);
    // The payload is an opaque word, including existing integer-tag bit views.
    static int __attribute__((force_align_arg_pointer)) SendPayloadRequest(
        RequestCompletionSession*, void* key, void* payload);
    // Ordinary owned APIs used by the known C++ callers.
    static void __attribute__((force_align_arg_pointer)) PublishHandle(
        RequestCompletionSession*, int handle);
    static int __attribute__((force_align_arg_pointer)) RewindEntries(RequestCompletionSession*);
    static void __attribute__((force_align_arg_pointer)) AttachNotificationSink(
        RequestCompletionSession*, unsigned first, void* second);
    static unsigned __attribute__((force_align_arg_pointer)) ReadStage(RequestCompletionSession*);
    static int __attribute__((force_align_arg_pointer)) DropPendingPointer(RequestCompletionSession*);
    static int __attribute__((force_align_arg_pointer)) TakeFirstFlaggedRecord(RequestCompletionSession*);
    static int __attribute__((force_align_arg_pointer)) ClearSecondaryRecordWords(RequestCompletionSession*);
    // Count peers with any bit set in the roster header, including all flags.
    // The native count requires a session and returns a full signed word.
    static int __attribute__((noipa, force_align_arg_pointer))
    CountFlaggedPeers(RequestCompletionSession*);

    // Session-wide pending-message selection and ordered retry policy.
    static int __attribute__((force_align_arg_pointer)) ServeSmallestPending(
        RequestCompletionSession*, int skipBusy, int flagged);
    static int __attribute__((force_align_arg_pointer)) TrimPendingMessages(
        RequestCompletionSession*);
    // Incoming-message admission, transport retagging and update publication.
    static void __attribute__((force_align_arg_pointer)) PublishUpdate(RequestCompletionSession*);
    static int __attribute__((force_align_arg_pointer)) JoinRoom(
        RequestCompletionSession*, void* key, void* third, void* fourth, void* fifth);
    static void __attribute__((force_align_arg_pointer,
        optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen"))) AcceptMessage(
        RequestCompletionSession*, void* key, void* message, int flag);
    static void __attribute__((force_align_arg_pointer)) ReceiveChatMessage(
        void* transport, void* message, RequestCompletionSession*);
    // Native cdecl lifecycle entries with explicit borrowed owner words.
    static void __attribute__((force_align_arg_pointer)) FinishPending(RequestCompletionSession*);
    static RequestCompletionSession* __attribute__((force_align_arg_pointer)) OpenService(
        RequestCompletionSession*, const char* first, const char* second);
    static RequestCompletionSession* __attribute__((force_align_arg_pointer)) CreateDefault(
        void* first, void* second);
    static RequestCompletionSession* __attribute__((force_align_arg_pointer)) CreateWithHooks(
        void* allocate, void* release, void* first, void* second);
    // Restart keeps its four payload words opaque and forwards the full result.
    static int __attribute__((force_align_arg_pointer)) Restart(
        RequestCompletionSession*, void* second, void* third, void* fourth, void* fifth);
    // Pending state publication, request sink binding and record resolution.
    static int __attribute__((force_align_arg_pointer)) SetNotificationWord(
        RequestCompletionSession*, unsigned value, int notify);
    static int __attribute__((force_align_arg_pointer)) CommitNotificationWord(
        RequestCompletionSession*, unsigned value);
    static int __attribute__((force_align_arg_pointer)) NotifyPendingChange(RequestCompletionSession*);
    static int __attribute__((force_align_arg_pointer)) OpenPendingRequest(
        RequestCompletionSession*, int mode, void* argument, void* callback, void* context);
    static int __attribute__((force_align_arg_pointer)) QuerySubject(
        RequestCompletionSession*, int* flag, void* subject);
    // The caller may supply another established prefix sharing these borrowed
    // service/sink words; this does not establish inheritance or full layout.
    static void* __attribute__((force_align_arg_pointer)) ResolveRequestRecord(
        RequestCompletionSession*, void* key, void* callback, void* context);
    // Room/roster teardown and authentication-driven lifetime transitions.
    static void __attribute__((force_align_arg_pointer)) TeardownRecords(RequestCompletionSession*);
    static void __attribute__((force_align_arg_pointer)) ClearChannelRoster(RequestCompletionSession*);
    static void __attribute__((force_align_arg_pointer)) Destroy(RequestCompletionSession*);
    static int __attribute__((force_align_arg_pointer)) LeaveSession(RequestCompletionSession*);
    static void __attribute__((force_align_arg_pointer)) DropOpenChannels(RequestCompletionSession*);
    static void __attribute__((force_align_arg_pointer)) HandleAuthenticationReply(
        void* transport, void* message, RequestCompletionSession*);
    // Original canonical entries keep EDX; ordinary C++ calls bypass them.
    static int __attribute__((naked)) ClassifyNotificationEntry(unsigned tag);
    static void __attribute__((naked)) PublishHandleEntry(RequestCompletionSession*, int handle);
private:
    static int __attribute__((noipa, force_align_arg_pointer)) PublishPendingRequests(
        RequestCompletionSession*, const char* const volatile* nameCell);
    static int __attribute__((force_align_arg_pointer)) ClassifyNotification(unsigned tag);
    struct EntryRecordWalk;
    struct PendingMessageSelection;
    struct MessageAdmission;
    struct PendingCompletion;
    struct ServiceOpening;
    struct SessionRestart;
    struct NotificationUpdate;
    struct RequestSink;
    struct RecordTeardown;
    struct ChannelRoster;
    struct AuthenticationReply;
    struct RequestOperation;
    enum class Publication { None, Always, WhenExpected };
    static Publication Route(unsigned tag);
    static void PublishResponse(RequestCompletionSession*, RequestResponse&, Publication);
    void CompleteNotification(RequestResponse&);
};
static_assert(offsetof(RequestResponse, result) == 8);
static_assert(offsetof(RequestCompletionSession, answer) == 0x10);
static_assert(offsetof(RequestCompletionSession, completionContext) == 0x28);
static_assert(offsetof(RequestCompletionSession, completion) == 0x2c);
static_assert(offsetof(RequestCompletionSession, expectMessageAnswer) == 0xbc);
} // namespace nfs::net
