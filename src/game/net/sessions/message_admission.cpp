#include "core/original_data/shared/online_mixed_operands.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/parameters/parameter_value_reader.h"
#include "game/net/parameters/parameter_lookup.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/string/byte_string.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Incoming message admission and its session update/room transport policy.


namespace nfs::str {
int ParseInt(const char* text, int fallback);
}  // namespace nfs::str

namespace nfs::net {
int IsClear_838160(const void* owner);
int Field18_83e390(const void* self);
void* FieldAt8cc_847b60(const void* object);
}  // namespace nfs::net

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
constexpr unsigned kTagChat = 0x63686174u;  // 'chat'
constexpr unsigned kTagClub = 0x636c7562u;  // 'club'
constexpr unsigned kTagAdmn = 0x61646d6eu;  // 'admn'

// The literals the image carries. Read through their addresses so that the
// addresses are what end up in the instructions, as they are in the original.
inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}

// ---------------------------------------------------------------------------
// The hooks the session hands out, and the two it registers with the transport.

using AllocFn = void*(unsigned size);
// self, kind, value, context -- raised by every path that changes the session.
using NotifyFn = void(void*, int, int, void*);
// self, message, context.
using DeliverFn = void(void*, void*, void*);

using Post7Fn = int(void*, void*, unsigned, void*, void*, void*,
                    void*);                                       // 0x00847E30

// The message-body copy of 0x00839C40. The original spends a word-wide run and
// a byte-wide tail on it; the bytes that land are the same either way.
inline void CopyForward(void* destination, const void* source, unsigned size) {
    __asm__ volatile("rep movsb"
                     : "+D"(destination), "+S"(source), "+c"(size)
                     :
                     : "memory", "cc");
}

}  // namespace

// 0x008367A0. Something changed: raise the flag and tell the update hook.
void RequestCompletionSession::PublishUpdate(RequestCompletionSession* self) {
    NotifyFn* const update = At<NotifyFn*>(self, 0x24);
    At<int>(self, 0x3c) = 1;
    if (update != nullptr) {
        update(self, 5, 0, At<void*>(self, 0x20));
    }
}

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Field18_83e390Fn = decltype(::nfs::net::Field18_83e390);

// 0x008384B0. The room join. It needs the entry's bit 4, no join already in
// flight, and a resolved address; the handle is stored and the update hook
// raised whichever way it went.
int RequestCompletionSession::JoinRoom(RequestCompletionSession* self, void* key,
                                       void* third, void* fourth, void* fifth) {
    if (At<int>(self, 0xc) == 5) {
        return -110;
    }
    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return -110;
    }
    void* const entry =
        ::nfs::net::NetworkNameLookup::FindRecord(
            At<void*>(self, 0x8), static_cast<const char*>(key));
    if (entry == nullptr) {
        return -110;
    }
    void* const record = At<void*>(entry, 0x100);
    if (record == nullptr) {
        return -110;
    }
    void* const peer = At<void*>(record, 0x0);
    if (((At<unsigned>(peer, 0xf8) >> 2) & 1u) == 0) {
        return -110;
    }
    if (At<int>(self, 0x68) != 0) {
        return -1;
    }

    void* const resolved =
        ::nfs::net::RequestCompletionSession::ResolveRequestRecord(
            self, key, fourth, fifth);
    if (resolved == nullptr) {
        return -8;
    }

    const int handle = ::nfs::CodeAt<Post7Fn>(0x00847e30u)(
        At<void*>(self, 0x8), resolved,
        reinterpret_cast<unsigned>(&::nfs::net::RequestCompletionSession::Complete),
        self,
        At<void*>(self, 0xb0), At<void*>(self, 0x8c), third);
    At<int>(self, 0x10) = handle != 0 ? handle : -1;
    PublishUpdate(self);
    return handle;
}

// 0x00839C40. One incoming message accepted into a peer's list. The path is
// long because the original checks four separate limits before it will take
// anything: the peer must be open, its list shorter than +0xA0 or willing to
// be served, the session's own count below +0x9C or willing to be trimmed.
//
// The body is copied into a block of exactly strlen(text) bytes -- no
// terminator. That is the original's arrangement and it is kept.
// Admission holds the resolved record through removal/trim and allocation
// callbacks. Message fields and callback slots stay borrowed at each old read.
struct RequestCompletionSession::MessageAdmission {
    RequestCompletionSession* self;
    void* key;
    void* message;
    int flag;
    void* record;
    void* node;

    bool Admit() {
        if (At<int>(self, 0xc) != 5) {
            RequestCompletionSession::AddNamedRecord(
                self, static_cast<const char*>(key), 0x100000u, 1u, nullptr, nullptr);
        }

        if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
            return false;
        }
        void* const entry =
            ::nfs::net::NetworkNameLookup::FindRecord(
                At<void*>(self, 0x8), static_cast<const char*>(key));
        if (entry == nullptr) {
            return false;
        }
        record = At<void*>(entry, 0x100);
        if (record == nullptr) {
            return false;
        }
        if (At<void*>(record, 0xc) == nullptr) {
            return false;
        }

        if (nfs::net::IsClear_838160(record) != 0 ||
            (At<unsigned>(At<void*>(record, 0x0), 0xf8) & 0x40000u) != 0) {
            if (flag == 0) {
                ::nfs::net::DocumentPendingEntries::RemoveAt(
                    static_cast<::nfs::net::DocumentPendingEntries*>(record), 0);
            }
        }

        if (static_cast<int>(::nfs::Named<Field18_83e390Fn>(&::nfs::net::Field18_83e390)(At<void*>(
            record, 0xc))) >=
            At<int>(self, 0xa0)) {
            if (nfs::net::DocumentPendingEntries::ServeNext(
                    self, static_cast<nfs::net::DocumentPendingEntries*>(record)) < 0) {
                return false;
            }
        }

        if (At<int>(self, 0x4c) >= At<int>(self, 0x9c)) {
            if (::nfs::net::RequestCompletionSession::TrimPendingMessages(
                    static_cast<::nfs::net::RequestCompletionSession*>(self)) != 0) {
                return false;
            }
        }

        return true;
    }

    void __attribute__((optimize("no-tree-loop-distribute-patterns",
                                 "no-optimize-strlen"))) CopyMessage() {
        At<int>(self, 0x4c) = At<int>(self, 0x4c) + 1;

        const char* text = At<const char*>(message, 0x14);
        unsigned length = 0;
        while (*text != '\0') {
            ++length;
            ++text;
            __asm__("" : "+r"(text));
        }

        node = At<AllocFn*>(self, 0x0)(0x18u);
        At<unsigned>(node, 0x0) = At<unsigned>(message, 0x0);
        At<unsigned>(node, 0x4) = At<unsigned>(message, 0x4);
        At<unsigned>(node, 0x8) = At<unsigned>(message, 0x8);
        At<unsigned>(node, 0xc) = At<unsigned>(message, 0xc);
        At<unsigned>(node, 0x10) = At<unsigned>(message, 0x10);
        ::nfs::StoreWord<unsigned>(node, 0x14, At<unsigned>(message, 0x14));

        const char* again = At<const char*>(message, 0x14);
        unsigned wanted = 0;
        while (*again != '\0') {
            ++wanted;
            ++again;
            __asm__("" : "+r"(again));
        }

        void* const body = At<AllocFn*>(self, 0x0)(wanted);
        At<void*>(node, 0x14) = body;
        CopyForward(body, At<const char*>(message, 0x14), length);
    }

    void Publish() {
        if (At<void*>(record, 0xc) != nullptr) {
            ::nfs::net::FilteredList::Append(static_cast<::nfs::net::FilteredList*>(At<void*>(record, 0xc)), node);
        }
        At<unsigned short>(record, 0x4) = 1;

        if (flag == 1) {
            void* const peer = At<void*>(record, 0x0);
            At<unsigned>(peer, 0xf8) |= 0x2000000u;
            RequestCompletionSession::PublishUpdate(self);
        }

        DeliverFn* const sink = At<DeliverFn*>(self, 0x1c);
        if (sink != nullptr) {
            sink(self, message, At<void*>(self, 0x18));
        }
    }
};

__attribute__((optimize("no-tree-loop-distribute-patterns", "no-optimize-strlen")))
void RequestCompletionSession::AcceptMessage(RequestCompletionSession* self,
                                              void* key, void* message, int flag) {
    MessageAdmission admission{self, key, message, flag};
    if (!admission.Admit()) {
        return;
    }
    admission.CopyMessage();
    admission.Publish();
}

// 0x00839E00. The chat message. The sender is read out of the USER field, and
// a 'chat' is retagged: 'club' when the text is the club recruitment line,
// 'admn' when the NOREPLY field says so, and 'chat' otherwise.
void RequestCompletionSession::ReceiveChatMessage(void*, void* message,
                                                  RequestCompletionSession* self) {
    char sender[0x10];
    ::nfs::net::ParameterValueReader::Read(
        ::nfs::net::ParameterLookup::Find(At<const char*>(message, 0x14),
                                        Literal(NFS_AT(rdata_008B68C4))),
        sender, 0x10, Literal(NFS_AT(notPresentText)));

    if (At<unsigned>(message, 0x0) != kTagChat) {
        return;
    }

    const int noreply = nfs::str::ParseInt(
        ::nfs::net::ParameterLookup::Find(At<const char*>(message, 0x14),
                                        Literal(NFS_AT(rdata_008C62EC))),
        0);

    At<unsigned>(message, 0x4) = kTagChat;
    if (::nfs::str::bytes::FindSubstring(At<const char*>(message, 0x14),
                                        Literal(NFS_AT(rdata_008C62BC))) != nullptr) {
        At<unsigned>(message, 0x4) = kTagClub;
    } else if (noreply != 0) {
        At<unsigned>(message, 0x4) = kTagAdmn;
    }

    AcceptMessage(self, sender, message, noreply);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008367a0, nfs::net::RequestCompletionSession::PublishUpdate);
NFS_DIAGNOSTIC_CODE(0x008367a0, nfs::net::RequestCompletionSession::PublishUpdate);
NFS_BIND_CODE(0x008384b0, nfs::net::RequestCompletionSession::JoinRoom);
NFS_DIAGNOSTIC_CODE(0x008384b0, nfs::net::RequestCompletionSession::JoinRoom);
NFS_BIND_CODE(0x00839c40, nfs::net::RequestCompletionSession::AcceptMessage);
NFS_DIAGNOSTIC_CODE(0x00839c40, nfs::net::RequestCompletionSession::AcceptMessage);
NFS_BIND_CODE(0x00839e00, nfs::net::RequestCompletionSession::ReceiveChatMessage);
NFS_DIAGNOSTIC_CODE(0x00839e00, nfs::net::RequestCompletionSession::ReceiveChatMessage);
