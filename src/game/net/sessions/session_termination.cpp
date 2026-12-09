#include "game/net/rooms/lobby_session.h"
#include "game/string/formatting/formatter.h"
#include "game/net/containers/filtered_list.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/memory/allocation/heap.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void TearDownSession_847850(void* session);
}
namespace nfs::net {
void Close_8491c0(void* session);
void* FieldAt8cc_847b60(const void* object);
int Field18_83e390(const void* self);
}
namespace nfs::sweep17 {
int CountEntriesWithFlags_837bf0(void* self, unsigned mask);
}

namespace nfs::net {
namespace {
template <class T> T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}
inline const char* Literal(unsigned address) {
    return reinterpret_cast<const char*>(address);
}
using CountFn = int(void*, unsigned);
using ContainerOfFn = void*(const void*);
using TearDownFn = void(void*);
using PeerDestroyFn = void(void*);
using FreeFn = void(void*);
using NotifyFn = void(void*, int, int, void*);
using LeaveFn = int(void*, const char*, unsigned, void*, void*);
using TeardownFn = void(void*);
using Field18_83e390Fn = decltype(::nfs::net::Field18_83e390);
constexpr unsigned kTagConn = 0x636f6e6eu;
constexpr unsigned kTagAuth = 0x61757468u;
constexpr unsigned kTagUser = 0x75736572u;
constexpr unsigned kTagNetw = 0x6e657477u;
constexpr unsigned kTagMsrc = 0x6d737263u;
constexpr unsigned kTagMiss = 0x6d697373u;
constexpr unsigned kTagBsod = 0x62736f64u;
} // namespace

// Reverse record traversal keeps each accessor fresh across peer callbacks.
// Cleanup remains normal-return-only: no RAII/unwind policy is introduced.
struct RequestCompletionSession::RecordTeardown {
    void* self;
    void ReleaseRooms() {
        const int count =
            ::nfs::Named<CountFn>(&::nfs::sweep17::CountEntriesWithFlags_837bf0)(self, 0xffffffffu);

        for (int index = count - 1; index >= 0; --index) {
            if (::nfs::Named<ContainerOfFn>(&::nfs::net::FieldAt8cc_847b60)(At<void*>(self, 0x08)) ==
                nullptr) {
                continue;
            }

            void* const room = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(::nfs::Named<ContainerOfFn>(&::nfs::net::FieldAt8cc_847b60)(At<void*>(self, 0x08))), index);
            if (room == nullptr) {
                continue;
            }

            void* const peer = At<void*>(room, 0x100);
            if (peer == nullptr) {
                continue;
            }

            ::nfs::net::DocumentPendingEntries::Purge(
                static_cast<::nfs::net::DocumentPendingEntries*>(peer), 0);
            FilteredList::Destroy(static_cast<FilteredList*>(At<void*>(peer, 0x0c)));

            // The order of the next three is the original's and it matters. The
            // back-pointer is read before +0x0C is cleared, and the room's own
            // +0x100 is cleared through that back-pointer rather than through
            // `room`: the peer's +0x00 is the room it belongs to, and on a peer
            // that has been moved it is not the room we are standing on.
            void* const owner = At<void*>(peer, 0x00);
            At<void*>(peer, 0x0c) = nullptr;
            if (owner != nullptr) {
                At<void*>(owner, 0x100) = nullptr;
            }

            At<PeerDestroyFn**>(peer, 0x10)[1](peer);
        }
    }
    void CloseStore() {
        ::nfs::Named<TearDownFn>(&::nfs::audio::TearDownSession_847850)(At<void*>(self, 0x08));
        At<void*>(self, 0x4c) = nullptr;
    }
};

void RequestCompletionSession::TeardownRecords(RequestCompletionSession* self) {
    if (self == nullptr) {
        return;
    }
    RecordTeardown teardown{self};
    teardown.ReleaseRooms();
    teardown.CloseStore();
}

// One borrowed roster, with distinct release-only and protocol-drop walks.
struct RequestCompletionSession::ChannelRoster {
    void* self;
    void Clear() {
        if (self == nullptr || At<void*>(self, 0xcc) == nullptr) {
            return;
        }
        for (int index =
                 static_cast<int>(::nfs::Named<Field18_83e390Fn>(&::nfs::net::Field18_83e390)(At<void*>(
                     self, 0xcc))) - 1;
             index >= 0; --index) {
            void* const element = reinterpret_cast<void*>(
                ::nfs::net::FilteredList::RemoveAt(::nfs::net::FilteredList::Borrow(At<void*>(self, 0xcc)), index));
            if (element != nullptr) {
                At<FreeFn*>(self, 0x4)(element);
            }
        }
        FilteredList::Destroy(static_cast<FilteredList*>(At<void*>(self, 0xcc)));
        At<void*>(self, 0xcc) = nullptr;
    }
    void DropChannelBits(void* channel) {
        for (unsigned bit = 1u; bit < 0x80u; bit += bit) {
            if ((At<unsigned>(channel, 0x24) & bit) == 0) {
                continue;
            }
            if (At<int>(self, 0xc) == 5) {
                continue;
            }
            RequestCompletionSession::AddNamedRecord(
                static_cast<RequestCompletionSession*>(self),
                static_cast<const char*>(channel), 0x100000u, bit, nullptr, nullptr);
        }
    }
    void DropOpen() {
        if (self == nullptr || At<void*>(self, 0xcc) == nullptr) {
            return;
        }

        for (int index =
                 static_cast<int>(::nfs::Named<Field18_83e390Fn>(&::nfs::net::Field18_83e390)(At<void*>(
                     self, 0xcc))) - 1;
             index >= 0; --index) {
            void* const channel =
                ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(At<void*>(self, 0xcc)), index);
            if (channel == nullptr) {
                continue;
            }
            DropChannelBits(channel);
            ::nfs::net::FilteredList::RemoveAt(::nfs::net::FilteredList::Borrow(At<void*>(self, 0xcc)), index);
            At<FreeFn*>(self, 0x4)(channel);
        }

        RequestCompletionSession::ClearChannelRoster(
            static_cast<RequestCompletionSession*>(self));
    }
};

void RequestCompletionSession::ClearChannelRoster(RequestCompletionSession* self) {
    ChannelRoster{self}.Clear();
}

void RequestCompletionSession::DropOpenChannels(RequestCompletionSession* self) {
    ChannelRoster{self}.DropOpen();
}

void RequestCompletionSession::Destroy(RequestCompletionSession* self) {
    if (self == nullptr) {
        return;
    }
    if (At<void*>(self, 0x8) != nullptr) {
        RequestCompletionSession::TeardownRecords(
        static_cast<RequestCompletionSession*>(self));
    }
    if (At<void*>(self, 0x8) != nullptr) {
        ::nfs::Named<TeardownFn>(&::nfs::net::Close_8491c0)(At<void*>(self, 0x8));
    }
    RequestCompletionSession::ClearChannelRoster(
        static_cast<RequestCompletionSession*>(self));
    ::nfs::memory::HeapFree(self);
}

int RequestCompletionSession::LeaveSession(RequestCompletionSession* self) {
    const int given = At<int>(self, 0xb8);
    At<int>(self, 0x14) = 5;
    At<unsigned>(self, 0x68) = 0;
    if (given == 0) {
        ::nfs::CodeAt<LeaveFn>(0x00848640u)(At<void*>(self, 0x8),
                                        Literal(NFS_AT(sharedZeroSentinel)), 5u, nullptr,
                                        nullptr);
    }
    (void)At<void* volatile>(self, 0x8);
    RequestCompletionSession::TeardownRecords(
            static_cast<RequestCompletionSession*>(self));
    RequestCompletionSession::ClearChannelRoster(
        static_cast<RequestCompletionSession*>(self));
    At<int>(self, 0xc) = 5;
    return 0;
}

// The response's classification and subsequent session transition are separate
// policies. All callback slots and state after transitions remain borrowed.
struct RequestCompletionSession::AuthenticationReply {
    void* self;
    void* message;
    void Classify() {
        const unsigned tag = At<unsigned>(message, 0x0);

        if (tag == kTagAuth) {
            const int code = At<int>(message, 0x8);
            if (code > static_cast<int>(kTagMiss)) {
                if (code == static_cast<int>(kTagMsrc)) {
                    At<int>(self, 0x38) = 6;
                } else if (code == static_cast<int>(kTagNetw)) {
                    At<int>(self, 0x38) = 5;
                } else if (code == static_cast<int>(kTagUser)) {
                    At<int>(self, 0x38) = 4;
                } else {
                    At<int>(self, 0x38) = 6;
                }
            } else if (code == static_cast<int>(kTagMiss)) {
                At<int>(self, 0x38) = 6;
            } else if (code > static_cast<int>(kTagBsod)) {
                At<int>(self, 0x38) = 6;
            } else if (code == static_cast<int>(kTagBsod)) {
                At<int>(self, 0x38) = 6;
            } else if (code == 0) {
                if (At<int>(self, 0x38) == 1) {
                    At<int>(self, 0x38) = 2;
                }
            } else if (code == static_cast<int>(kTagAuth)) {
                At<int>(self, 0x38) = 3;
            } else {
                At<int>(self, 0x38) = 6;
            }
        } else if (tag == kTagConn) {
            switch (At<unsigned>(message, 0x4)) {
                case 0u:
                    break;
                case 1u:
                    At<int>(self, 0x38) = 1;
                    break;
                case 2u:
                    At<int>(self, 0x38) = 5;
                    break;
                case 3u:
                    At<int>(self, 0x38) = 7;
                    break;
                case 4u:
                    At<int>(self, 0x38) = 5;
                    break;
                case 5u:
                    break;
                case 6u:
                    if (At<int>(self, 0x38) == 2) {
                        At<int>(self, 0x38) = 0;
                    }
                    break;
                default:
                    At<int>(self, 0x38) = 6;
                    break;
            }
        } else {
            char line[0x80];
            ::nfs::str::format::PrintfFormatter::PrintBuffer(
                line, Literal(NFS_AT(rdata_008C6294)), 0, 0, 0,
                static_cast<int>(static_cast<signed char>(tag & 0xffu)));
        }
    }
    void FinishTransition() {
        const int state = At<int>(self, 0x38);
        if (state == 1) {
            return;
        }
        if (state == 2) {
            const bool down = At<int>(self, 0xc) == 5;
            At<int>(self, 0x10) = 0;
            At<int>(self, 0x14) = 1;
            if (!down) {
                At<int>(self, 0xc) = 1;
                LobbySession::RequestRosterLists(
                    LobbySession::Borrow(At<void*>(self, 0x8)),
                    CodeAddress<void*>(0x00836be0u), self);
                RequestCompletionSession::DropOpenChannels(
                    static_cast<RequestCompletionSession*>(self));
            }
        } else {
            RequestCompletionSession::TeardownRecords(
                static_cast<RequestCompletionSession*>(self));
        }

        NotifyFn* const connected = At<NotifyFn*>(self, 0x34);
        if (connected != nullptr) {
            connected(self, 1, At<int>(self, 0x38), At<void*>(self, 0x30));
        }
    }
};

void RequestCompletionSession::HandleAuthenticationReply(
    void*, void* message, RequestCompletionSession* self) {
    AuthenticationReply reply{self, message};
    reply.Classify();
    reply.FinishTransition();
}

} // namespace nfs::net

NFS_BIND_CODE(0x00838930, nfs::net::RequestCompletionSession::TeardownRecords);
NFS_DIAGNOSTIC_CODE(0x00838930, nfs::net::RequestCompletionSession::TeardownRecords);

NFS_BIND_CODE(0x008368f0, nfs::net::RequestCompletionSession::ClearChannelRoster);
NFS_DIAGNOSTIC_CODE(0x008368f0, nfs::net::RequestCompletionSession::ClearChannelRoster);

NFS_BIND_CODE(0x00839320, nfs::net::RequestCompletionSession::Destroy);
NFS_DIAGNOSTIC_CODE(0x00839320, nfs::net::RequestCompletionSession::Destroy);

NFS_BIND_CODE(0x00839440, nfs::net::RequestCompletionSession::LeaveSession);
NFS_DIAGNOSTIC_CODE(0x00839440, nfs::net::RequestCompletionSession::LeaveSession);

NFS_BIND_CODE(0x00839a20, nfs::net::RequestCompletionSession::DropOpenChannels);
NFS_DIAGNOSTIC_CODE(0x00839a20, nfs::net::RequestCompletionSession::DropOpenChannels);

NFS_BIND_CODE(0x00839ac0, nfs::net::RequestCompletionSession::HandleAuthenticationReply);
NFS_DIAGNOSTIC_CODE(0x00839ac0, nfs::net::RequestCompletionSession::HandleAuthenticationReply);
