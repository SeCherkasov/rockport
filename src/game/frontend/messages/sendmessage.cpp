#include "game/net/containers/filtered_list.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/sessions/document_pending_entries.h"
#include "game/net/sessions/request_completion_session.h"
#include "game/string/byte_string.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep17 {
int CountEntriesWithFlags_837bf0(void* self, unsigned mask);
}  // namespace nfs::sweep17



// Broadcast, OnEntryEvent, SendMessage, EA library unit 23.


namespace nfs::net {
void* FieldAt8cc_847b60(const void* object);
}  // namespace nfs::net

namespace nfs::sweep17 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline char* Bytes(void* base, unsigned offset) {
    return reinterpret_cast<char*>(static_cast<unsigned char*>(base) + offset);
}
constexpr unsigned kTagGinv = 0x67696e76u;  // 'ginv'
constexpr unsigned kTagPget = 0x70676574u;  // 'pget'
// self, kind, value, context -- raised by every path that changes the session.
using NotifyFn = void(void*, int, int, void*);
// self, attachment, flag, context.
using RecordFn = void(void*, void*, unsigned, void*);

using CountFn = int(void*, unsigned);                             // 0x00837BF0
using Post7bFn = int(void*, void*, unsigned, unsigned, void*, void*,
                     void*);                                      // 0x008489A0

}  // namespace

// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.

// 0x00838360. The same, one call deeper: it carries +0x8C along, clears the
// deadline for kind 2, and raises the update hook when it is through.
int SendMessage_838360(void* self, void* key, unsigned kind, void* done,
                       void* context) {
    if (kind == 2u) {
        At<unsigned>(self, 0x68) = 0;
        At<unsigned char>(self, 0x6c) = 0;
    }

    At<void*>(self, 0x2c) = done;
    At<void*>(self, 0x28) = context;

    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return -8;
    }
    void* const entry =
        ::nfs::net::NetworkNameLookup::FindRecord(
            At<void*>(self, 0x8), static_cast<const char*>(key));
    if (entry == nullptr) {
        return -8;
    }
    void* const record = At<void*>(entry, 0x100);
    if (record == nullptr) {
        return -8;
    }
    void* const peer = At<void*>(record, 0x0);
    if (peer == nullptr) {
        return -8;
    }

    const int handle = ::nfs::CodeAt<Post7bFn>(0x008489a0u)(
        At<void*>(self, 0x8), peer, kind,
        reinterpret_cast<unsigned>(&::nfs::net::RequestCompletionSession::Complete),
        self,
        At<void*>(self, 0xb0), At<void*>(self, 0x8c));
    At<int>(self, 0x10) = handle != 0 ? handle : -1;

    NotifyFn* const update = At<NotifyFn*>(self, 0x24);
    At<int>(self, 0x3c) = 1;
    if (update != nullptr) {
        update(self, 5, 0, At<void*>(self, 0x20));
    }
    return handle;
}

// 0x00838420. The same message sent to every roster entry whose flag word
// carries bit 0x20000. What comes back is the last send's answer.
int Broadcast_838420(void* self, void* done, void* context) {
    int answer = 0;
    const int count = ::nfs::Named<CountFn>(&::nfs::sweep17::CountEntriesWithFlags_837bf0)(self, 0xffffffffu);
    if (count <= 0) {
        return answer;
    }

    for (int index = 0; index < count; ++index) {
        if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
            continue;
        }
        void* const entry = ::nfs::net::FilteredList::ValueAt(::nfs::net::FilteredList::Borrow(nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8))), index);
        if (entry == nullptr) {
            continue;
        }
        void* const record = At<void*>(entry, 0x100);
        if (record == nullptr) {
            continue;
        }
        void* const peer = At<void*>(record, 0x0);
        if ((At<unsigned>(peer, 0xf8) & 0x20000u) == 0) {
            continue;
        }
        answer = SendMessage_838360(self, peer, 2u, done, context);
    }
    return answer;
}

// 0x00839150. What the transport reports about one roster entry. 'pget' goes
// straight to the page hook. 'ginv' is a small state machine over the flag it
// arrived with, and note that the flag itself is rewritten to 0x8000 on the
// path where the entry is already on screen -- the record hook is told 0x8000,
// not the 8 that came in.
void OnEntryEvent_839150(void*, void* entry, unsigned tag, unsigned flag,
                         void* self) {
    void* const record = At<void*>(entry, 0x100);
    if (record == nullptr) {
        return;
    }

    if (tag == kTagPget) {
        RecordFn* const page = At<RecordFn*>(self, 0x60);
        if (page != nullptr) {
            page(self, record, flag, At<void*>(self, 0x64));
        }
        return;
    }
    if (tag != kTagGinv) {
        return;
    }

    if (flag == 0x4000000u) {
        At<unsigned>(At<void*>(record, 0x0), 0xf8) |= 0x4000000u;
    } else if (flag == 8u) {
        if (::nfs::net::DocumentPendingEntries::IsShown(static_cast<::nfs::net::DocumentPendingEntries*>(record)) != 0) {
            At<unsigned>(At<void*>(record, 0x0), 0xf8) |= 0x8000u;
            flag = 0x8000u;
            At<unsigned>(self, 0x68) = 0;
        } else {
            if (At<int>(self, 0xb4) > 0) {
                At<unsigned>(self, 0x68) =
                    At<unsigned>(self, 0x50) +
                    static_cast<unsigned>(At<int>(self, 0xb4)) * 1000u;
            }
            ::nfs::str::bytes::CopyPadded(Bytes(self, 0x6c),
                                          At<const char*>(record, 0x0), 0x20u);
        }
    } else if (flag == 0x8000u || flag == 0x800u || flag == 0x400u) {
        At<unsigned>(self, 0x68) = 0;
        if (flag == 0x400u) {
            ::nfs::CodeAt<Post7bFn>(0x008489a0u)(
                At<void*>(self, 0x8), At<void*>(record, 0x0), 2u, 0u, nullptr,
                nullptr, At<void*>(self, 0x8c));
        }
    } else if (flag == 0x400000u) {
        if ((At<unsigned>(At<void*>(record, 0x0), 0xf8) & 0x200u) != 0) {
            ::nfs::CodeAt<Post7bFn>(0x008489a0u)(
                At<void*>(self, 0x8), At<void*>(record, 0x0), 1u, 0u, nullptr,
                nullptr, At<void*>(self, 0x8c));
            return;
        }
    }

    RecordFn* const hook = At<RecordFn*>(self, 0x58);
    if (hook != nullptr) {
        hook(self, record, flag, At<void*>(self, 0x5c));
        if (flag == 0x4000000u) {
            SendMessage_838360(self, At<void*>(record, 0x0), 2u, nullptr,
                               nullptr);
        }
    }

    NotifyFn* const update = At<NotifyFn*>(self, 0x24);
    At<int>(self, 0x3c) = 1;
    if (update != nullptr) {
        update(self, 5, 0, At<void*>(self, 0x20));
    }
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x00838360, nfs::sweep17::SendMessage_838360);
NFS_DIAGNOSTIC_CODE(0x00838360, nfs::sweep17::SendMessage_838360);
NFS_BIND_CODE(0x00838420, nfs::sweep17::Broadcast_838420);
NFS_DIAGNOSTIC_CODE(0x00838420, nfs::sweep17::Broadcast_838420);
NFS_BIND_CODE(0x00839150, nfs::sweep17::OnEntryEvent_839150);
NFS_DIAGNOSTIC_CODE(0x00839150, nfs::sweep17::OnEntryEvent_839150);
