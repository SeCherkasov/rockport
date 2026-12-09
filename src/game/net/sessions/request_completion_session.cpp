#include "game/net/rooms/lobby_session.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/net/containers/filtered_list.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::leaf {
template <unsigned Offset> void StoreInto(void* object, unsigned value);
template <unsigned First, unsigned Second>
void StoreTwoInto(void* object, unsigned first, unsigned second);
}
namespace nfs::sweep17 {
int CountEntriesWithFlags_837bf0(void* self, unsigned mask);
}

namespace nfs::net {
void SetText_848560(void* self, const char* text);
void* FieldAt8cc_847b60(const void* service);

RequestCompletionSession::Publication RequestCompletionSession::Route(unsigned tag) {
    switch (tag) {
    case 0x62726463u: // brdc
    case 0x73656e64u: // send
        return Publication::WhenExpected;
    case 0x67696e76u: // ginv
    case 0x64656c75u: // delu
    case 0x61646475u: // addu
    case 0x65707374u: // epst
    case 0x696e7674u: // invt
    case 0x75736572u: // user
        return Publication::Always;
    default:
        return Publication::None;
    }
}

void RequestCompletionSession::PublishResponse(RequestCompletionSession* session,
                                               RequestResponse& response,
                                               Publication publication) {
    if (publication == Publication::None) return;
    // Even an unsolicited send/broadcast normalizes FULL before the BC gate.
    if (static_cast<unsigned>(response.result) == 0x66756c6cu) response.result = -5;
    if (publication == Publication::WhenExpected && session->expectMessageAnswer == 0)
        return;
    const int result = response.result;
    session->answer = result == -1 ? -999 : result;
}

void RequestCompletionSession::CompleteNotification(RequestResponse& response) {
    Notification* const callback = completion;
    if (callback == nullptr) return;
    // Classification may call out: hold the callback and snapshot these words
    // in native order before it runs. A reentrant replacement is cleared too.
    void* const context = completionContext;
    const int result = response.result;
    const unsigned tag = response.tag;
    const int kind = ClassifyNotification(tag);
    callback(this, kind, result, context);
    completion = nullptr;
}

void RequestCompletionSession::Complete(void*, RequestResponse* response,
                                        RequestCompletionSession* session) {
    const unsigned tag = response->tag;
    PublishResponse(session, *response, Route(tag));
    // Keep the native late null test: recognized publication tags already
    // dereference session, whereas unrelated tags may carry a null context.
    if (session != nullptr) session->CompleteNotification(*response);
}

// Borrow the observed session words without extending the completion view or
// imposing volatile policy on the request operations. Service() is a fresh
// load at each old access site, including after callbacks.
struct RequestCompletionSession::RequestOperation {
    void* self;

    template <class T> T& Word(unsigned offset) const {
        return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
    }
    void* Service() const { return Word<void*>(0x08); }


    // Teardown may replace the service. Capture only its post-callback value;
    // a missing service leaves both old state words untouched.
    void ReleaseService() const {
        void* const object = Service();
        if (object == nullptr) {
            return;
        }
        ::nfs::CodeAt<void(void*)>(0x00848c80u)(object);
        Word<int>(0x38) = 0;
        Word<int>(0xc) = 0;
    }

    bool RefusesRequest200(void* key) const {
        if (FieldAt8cc_847b60(Service()) != nullptr) {
            void* const entry =
                ::nfs::net::NetworkNameLookup::FindRecord(Service(), static_cast<const char*>(key));
            if (entry != nullptr) {
                void* const record = *reinterpret_cast<void**>(
                    static_cast<unsigned char*>(entry) + 0x100);
                if (record != nullptr) {
                    void* const header = *static_cast<void**>(record);
                    if ((*reinterpret_cast<unsigned*>(
                            static_cast<unsigned char*>(header) + 0xf8) & 0x2000000u) != 0) {
                        return true;
                    }
                }
            }
        }
        return false;
    }

    void BindEntryWalk() const {
        FilteredList::SetSort(FieldAt8cc_847b60(Service()),
            self, nullptr, reinterpret_cast<FilteredList::ValueCompare*>(Word<unsigned>(0x40)));
        FilteredList::MarkHeavy(FieldAt8cc_847b60(Service()), 1);
    }
    int RefreshEntryWalk() const {
        return FilteredList::Refresh(
            static_cast<FilteredList*>(FieldAt8cc_847b60(Service())));
    }

    void BeginClose() const {
        Word<int>(0x10) = 0;
        Word<void*>(0x14) = reinterpret_cast<void*>(1);
        LobbySession::RequestRosterLists(
            LobbySession::Borrow(Service()), CodeAddress<void*>(0x00836be0u), self);
    }
    void* FinishClose() const {
        if (Word<int>(0xb8) == 0) {
            ::nfs::CodeAt<int(void*, int, void*, int, int)>(0x00848640u)(
                Service(), 0, Word<void*>(0x14), 0, 1);
        }
        (void)Word<void* volatile>(0x08);
        Word<int>(0xc) = 1;
        return FieldAt8cc_847b60(Service());
    }

    void PublishNameAndHandle(const char* name, int handle) const {
        ::nfs::Named<void(void*, const char*)>(&SetText_848560)(Service(), name);
        if (handle != -1) {
            nfs::leaf::StoreInto<0x4dcu>(Service(), static_cast<unsigned>(handle));
        }
    }
    void PublishArgument(void* argument, int extra) const {
        Word<void*>(0x14) = argument;
        if (Word<int>(0xb8) == 0) {
            ::nfs::CodeAt<int(void*, int, void*, int, int)>(0x00848640u)(
                Service(), 0, argument, extra, 0);
        }
    }

    void PrepareKey(void* key, void* notification, void* context) const {
        Word<void*>(0x2c) = notification;
        Word<void*>(0x28) = context;
        if (FieldAt8cc_847b60(Service()) != nullptr) {
            ::nfs::net::NetworkNameLookup::FindRecord(Service(), static_cast<const char*>(key));
        }
    }
    int OpenHandle(void* key) const {
        using OpenFn = int(void*, void*, void*, void*, int);
        int const handle = ::nfs::CodeAt<OpenFn>(0x00848240u)(
            Service(), key, reinterpret_cast<void*>(&RequestCompletionSession::Complete),
            self, Word<int>(0xb0));
        if (handle == 0) {
            Word<int>(0x10) = -1;
            return 0;
        }
        Word<int>(0x10) = handle;
        return handle;
    }
};

// 0x00837000: one explicit word, full final container pointer, caller cleanup.
void* RequestCompletionSession::Close(RequestCompletionSession* session) {
    const RequestOperation request{session};
    request.BeginClose();
    return request.FinishClose();
}

// 0x00837070: preserve the spent marker and return the entire old handle.
int RequestCompletionSession::RetireHandle(RequestCompletionSession* session) {
    const RequestOperation request{session};
    if (session == nullptr) {
        return -0x6d;
    }
    int const handle = request.Word<int>(0x10);
    if (handle != -1) {
        request.Word<int>(0x10) = -0x6d;
    }
    return handle;
}

// 0x008379B0: five explicit words, including the unmodified notification extra.
int RequestCompletionSession::Commit(RequestCompletionSession* session, void* argument,
                                     int handle, const char* name, int extra) {
    const RequestOperation request{session};
    if (session == nullptr || request.Word<int>(0x38) != 2) {
        return -4;
    }
    request.PublishNameAndHandle(name, handle);
    request.PublishArgument(argument, extra);
    return 0;
}

// 0x008380F0: publish both callback words even when the first is null.
int RequestCompletionSession::OpenForKey(RequestCompletionSession* session, void* key,
                                        void* notification, void* context) {
    const RequestOperation request{session};
    request.PrepareKey(key, notification, context);
    return request.OpenHandle(key);
}

// 0x008392E0: no formal reply. Cleanup is normal-return-only as before.
void RequestCompletionSession::Shutdown(RequestCompletionSession* session) {
    const RequestOperation request{session};
    if (session == nullptr) {
        return;
    }
    TeardownRecords(session);
    request.ReleaseService();
}

// 0x00839530: only the observed header bit refuses this request.
int RequestCompletionSession::SendCheckedRequest(RequestCompletionSession* session,
                                                 void* key, void* first, void* second) {
    const RequestOperation request{session};
    if (request.RefusesRequest200(key)) {
        return -2;
    }
    return AddNamedRecord(session, static_cast<const char*>(key), 0x200u, 0u,
                          first, second);
}

// 0x008395A0: the unguarded member of the same request family.
int RequestCompletionSession::SendRequest(RequestCompletionSession* session,
                                          void* key, void* first, void* second) {
    return AddNamedRecord(session, static_cast<const char*>(key), 4u, 0u,
                          first, second);
}

// 0x008395D0: test the spent state once, before either callback-capable send.
int RequestCompletionSession::SendRequestPair(RequestCompletionSession* session,
                                              void* key, void* first, void* second) {
    const RequestOperation request{session};
    if (request.Word<int>(0xc) == 5) {
        return -0x6e;
    }
    const char* const name = static_cast<const char*>(key);
    RemoveNamedRecord(session, name, 0x100000u, nullptr, nullptr);
    return RemoveNamedRecord(session, name, 4u, first, second);
}

// 0x00839770: preserve the full third word and the provider's entire reply.
int RequestCompletionSession::SendPayloadRequest(RequestCompletionSession* session,
                                                 void* key, void* payload) {
    const RequestOperation request{session};
    if (request.Word<int>(0xc) == 5) {
        return -0x6e;
    }
    return AddNamedRecord(session, static_cast<const char*>(key), 0x100000u,
                          reinterpret_cast<unsigned>(payload), nullptr, nullptr);
}

// Reuse the original EDX dependency at 836B06 -> call EDX, and 83822E's
// post-StoreHandle EDX test. Same save/copy/call/lea/pop protocol as the
// accepted KEEP_EDX entries, with explicit CFA rows for these moved entries.
int RequestCompletionSession::ClassifyNotificationEntry(unsigned) {
    __asm__ volatile(
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t"
        "push 0x8(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "lea 0x4(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -4\n\t"
        "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
        :: "i"(&RequestCompletionSession::ClassifyNotification));
    __builtin_unreachable();
}

void RequestCompletionSession::PublishHandleEntry(RequestCompletionSession*, int) {
    __asm__ volatile(
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 2, -8\n\t"
        "push 0xc(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push 0xc(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "lea 0x8(%%esp), %%esp\n\t.cfi_adjust_cfa_offset -8\n\t"
        "pop %%edx\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 2\n\tret"
        :: "i"(&RequestCompletionSession::PublishHandle));
    __builtin_unreachable();
}

int RequestCompletionSession::ClassifyNotification(unsigned tag) {
    if (tag == 0x73656e64u) {
        return 7;
    }
    if (tag == 0x62726463u) {
        return 7;
    }
    if (tag == 0x61646475u) {
        return 2;
    }
    if (tag == 0x64656c75u) {
        return 3;
    }
    if (tag == 1u) {
        return 1;
    }
    if (tag == 0x75736572u) {
        return 6;
    }
    if (tag == 0x65707374u) {
        return 8;
    }
    if (tag == 0x696e7674u) {
        return 9;
    }
    return tag == 0x67696e76u ? 9 : 10;
}

void RequestCompletionSession::PublishHandle(RequestCompletionSession* session, int handle) {
    const RequestOperation request{session};
    if (handle == 0) {
        request.Word<int>(0x10) = -1;
        return;
    }
    request.Word<int>(0x10) = handle;
}

int RequestCompletionSession::RewindEntries(RequestCompletionSession* session) {
    const RequestOperation request{session};
    if (FieldAt8cc_847b60(request.Service()) == nullptr) {
        return 0;
    }
    request.BindEntryWalk();
    return request.RefreshEntryWalk();
}

void RequestCompletionSession::AttachNotificationSink(RequestCompletionSession* session,
                                                      unsigned first, void* second) {
    const RequestOperation request{session};
    if (session == nullptr || second == nullptr) {
        return;
    }
    request.Word<void*>(0x44) = second;
    nfs::leaf::StoreTwoInto<0x9c4u, 0x9c8u>(
        request.Service(), first, reinterpret_cast<unsigned>(second));
}

unsigned RequestCompletionSession::ReadStage(RequestCompletionSession* session) {
    const RequestOperation request{session};
    return session == nullptr ? 0u : request.Word<unsigned>(0x38);
}

int RequestCompletionSession::DropPendingPointer(RequestCompletionSession* session) {
    const RequestOperation request{session};
    if (request.Word<void*>(0x3c) == nullptr) {
        return -1;
    }
    request.Word<void*>(0x3c) = nullptr;
    return 0x63;
}

// The initial signed count is held through callbacks. Each index resolves the
// current service/container twice, then reads the current entry's record word.
struct RequestCompletionSession::EntryRecordWalk {
    RequestCompletionSession* const session;
    int const count;

    explicit EntryRecordWalk(RequestCompletionSession* owner)
        : session(owner), count(::nfs::Named<int(void*, unsigned)>(
              &::nfs::sweep17::CountEntriesWithFlags_837bf0)(owner, 0xffffffffu)) {}

    void* RecordAt(int index) const {
        const RequestOperation request{session};
        if (FieldAt8cc_847b60(request.Service()) == nullptr) {
            return nullptr;
        }
        void* const entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(FieldAt8cc_847b60(request.Service())), index);
        if (entry == nullptr) {
            return nullptr;
        }
        return *reinterpret_cast<void**>(static_cast<unsigned char*>(entry) + 0x100);
    }
};

// Selection borrows one out-word across every document, exactly as the original
// loop does. Ties replace the held leader; no document pointer is reacquired.
struct RequestCompletionSession::PendingMessageSelection {
    unsigned smallest = 0xffffffffu;
    unsigned best = 0xffffffffu;
    DocumentPendingEntries* leader = nullptr;
    int leaderIndex = -1;

    template <class T> static T& Word(void* base, unsigned offset) {
        return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
    }

    void Consider(DocumentPendingEntries* document, int skipBusy, int flagged) {
        if (skipBusy != 0) {
            // Deliberately no document/header guard on this original path.
            const unsigned word = Word<unsigned>(document->header, 0xf8);
            const bool wide = (word & 0xc0000u) != 0;
            const bool marked =
                ((word >> 2) & 1u) != 0 || (word & 0x200u) != 0;
            if (wide || marked) {
                return;
            }
        }
        const int index = DocumentPendingEntries::SelectSmallest(
            document, flagged, &smallest);
        if (index > -1 && smallest <= best) {
            best = smallest;
            leader = document;
            leaderIndex = index;
        }
    }

    int RemoveLeader() const {
        using Free = void(void* block);
        if (leader == nullptr) {
            return -1;
        }
        if (::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(leader->entries), leaderIndex) != nullptr) {
            void* const owner = leader->releaseOwner;
            if (owner != nullptr) {
                --Word<int>(owner, 0x4c);
            }
        }
        void* const container = leader->entries;
        void* const owner = leader->releaseOwner;
        if (leaderIndex >= 0) {
            void* const removed = reinterpret_cast<void*>(::nfs::net::FilteredList::RemoveAt(::nfs::net::FilteredList::Borrow(container), leaderIndex));
            if (removed != nullptr) {
                Word<Free*>(owner, 0x4)(Word<void*>(removed, 0x14));
                Word<Free*>(owner, 0x4)(removed);
            }
        }
        return 0;
    }
};

// 0x00838CC0. Count once, resolve each current record, then remove the leader.
int RequestCompletionSession::ServeSmallestPending(
    RequestCompletionSession* session, int skipBusy, int flagged) {
    PendingMessageSelection selection;
    const EntryRecordWalk walk{session};
    if (walk.count <= 0) {
        return -1;
    }
    for (int index = 0; index < walk.count; ++index) {
        auto* const document = static_cast<DocumentPendingEntries*>(walk.RecordAt(index));
        selection.Consider(document, skipBusy, flagged);
    }
    return selection.RemoveLeader();
}

// 0x00838E20. Preserve the four retry combinations and the complete last reply.
int RequestCompletionSession::TrimPendingMessages(RequestCompletionSession* session) {
    int answer = ServeSmallestPending(session, 1, 1);
    if (answer != 0) {
        answer = ServeSmallestPending(session, 1, 0);
        if (answer != 0) {
            answer = ServeSmallestPending(session, 0, 1);
            if (answer != 0) {
                answer = ServeSmallestPending(session, 0, 0);
            }
        }
    }
    return answer;
}

int RequestCompletionSession::TakeFirstFlaggedRecord(RequestCompletionSession* session) {
    const EntryRecordWalk walk{session};
    for (int index = 0; index < walk.count; ++index) {
        void* const record = walk.RecordAt(index);
        if (record == nullptr) {
            continue;
        }
        auto& word = *reinterpret_cast<unsigned short*>(
            static_cast<unsigned char*>(record) + 0x4);
        if (word != 0) {
            word = 0;
            return index;
        }
    }
    return -1;
}

int RequestCompletionSession::ClearSecondaryRecordWords(RequestCompletionSession* session) {
    const EntryRecordWalk walk{session};
    for (int index = 0; index < walk.count; ++index) {
        void* const record = walk.RecordAt(index);
        if (record == nullptr) {
            continue;
        }
        *reinterpret_cast<unsigned short*>(static_cast<unsigned char*>(record) + 0x6) = 0;
    }
    return 0;
}
} // namespace nfs::net
NFS_BIND_CODE(0x00836a90, nfs::net::RequestCompletionSession::Complete);
NFS_DIAGNOSTIC_CODE(0x00836a90, nfs::net::RequestCompletionSession::Complete);
NFS_BIND_CODE(0x00837000, nfs::net::RequestCompletionSession::Close);
NFS_DIAGNOSTIC_CODE(0x00837000, nfs::net::RequestCompletionSession::Close);
NFS_BIND_CODE(0x00837070, nfs::net::RequestCompletionSession::RetireHandle);
NFS_DIAGNOSTIC_CODE(0x00837070, nfs::net::RequestCompletionSession::RetireHandle);
NFS_BIND_CODE(0x008379b0, nfs::net::RequestCompletionSession::Commit);
NFS_DIAGNOSTIC_CODE(0x008379b0, nfs::net::RequestCompletionSession::Commit);
NFS_BIND_CODE(0x008380f0, nfs::net::RequestCompletionSession::OpenForKey);
NFS_DIAGNOSTIC_CODE(0x008380f0, nfs::net::RequestCompletionSession::OpenForKey);
NFS_BIND_CODE(0x008392e0, nfs::net::RequestCompletionSession::Shutdown);
NFS_DIAGNOSTIC_CODE(0x008392e0, nfs::net::RequestCompletionSession::Shutdown);
NFS_BIND_CODE(0x00839530, nfs::net::RequestCompletionSession::SendCheckedRequest);
NFS_DIAGNOSTIC_CODE(0x00839530, nfs::net::RequestCompletionSession::SendCheckedRequest);
NFS_BIND_CODE(0x008395a0, nfs::net::RequestCompletionSession::SendRequest);
NFS_DIAGNOSTIC_CODE(0x008395a0, nfs::net::RequestCompletionSession::SendRequest);
NFS_BIND_CODE(0x008395d0, nfs::net::RequestCompletionSession::SendRequestPair);
NFS_DIAGNOSTIC_CODE(0x008395d0, nfs::net::RequestCompletionSession::SendRequestPair);
NFS_BIND_CODE(0x00839770, nfs::net::RequestCompletionSession::SendPayloadRequest);
NFS_DIAGNOSTIC_CODE(0x00839770, nfs::net::RequestCompletionSession::SendPayloadRequest);
NFS_BIND_CODE(0x008366b0, nfs::net::RequestCompletionSession::ClassifyNotificationEntry);
NFS_DIAGNOSTIC_CODE(0x008366b0, nfs::net::RequestCompletionSession::ClassifyNotificationEntry);
NFS_BIND_CODE(0x00836780, nfs::net::RequestCompletionSession::PublishHandleEntry);
NFS_DIAGNOSTIC_CODE(0x00836780, nfs::net::RequestCompletionSession::PublishHandleEntry);
NFS_BIND_CODE(0x00836e40, nfs::net::RequestCompletionSession::RewindEntries);
NFS_DIAGNOSTIC_CODE(0x00836e40, nfs::net::RequestCompletionSession::RewindEntries);
NFS_BIND_CODE(0x00836ea0, nfs::net::RequestCompletionSession::AttachNotificationSink);
NFS_DIAGNOSTIC_CODE(0x00836ea0, nfs::net::RequestCompletionSession::AttachNotificationSink);
NFS_BIND_CODE(0x00836ff0, nfs::net::RequestCompletionSession::ReadStage);
NFS_DIAGNOSTIC_CODE(0x00836ff0, nfs::net::RequestCompletionSession::ReadStage);
NFS_BIND_CODE(0x00837810, nfs::net::RequestCompletionSession::DropPendingPointer);
NFS_DIAGNOSTIC_CODE(0x00837810, nfs::net::RequestCompletionSession::DropPendingPointer);
NFS_BIND_CODE(0x008385c0, nfs::net::RequestCompletionSession::TakeFirstFlaggedRecord);
NFS_DIAGNOSTIC_CODE(0x008385c0, nfs::net::RequestCompletionSession::TakeFirstFlaggedRecord);
NFS_BIND_CODE(0x00838640, nfs::net::RequestCompletionSession::ClearSecondaryRecordWords);
NFS_DIAGNOSTIC_CODE(0x00838640, nfs::net::RequestCompletionSession::ClearSecondaryRecordWords);

NFS_BIND_CODE(0x00838cc0, nfs::net::RequestCompletionSession::ServeSmallestPending);
NFS_DIAGNOSTIC_CODE(0x00838cc0, nfs::net::RequestCompletionSession::ServeSmallestPending);
NFS_BIND_CODE(0x00838e20, nfs::net::RequestCompletionSession::TrimPendingMessages);
NFS_DIAGNOSTIC_CODE(0x00838e20, nfs::net::RequestCompletionSession::TrimPendingMessages);
