#include "game/net/rooms/lobby_session.h"
#include "game/net/containers/network_name_lookup.h"
#include "game/net/sessions/request_completion_session.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
void* FieldAt8cc_847b60(const void* object);
}
namespace nfs::leaf {
template <unsigned Off> void StoreInto(void* object, unsigned value);
}

namespace nfs::net {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
} // namespace

// The ready-state policy and notification packet are shared, but the public
// operations decide whether its full reply is returned or deliberately ignored.
// Local state keeps the original raw word access, not a typed instance view.
struct RequestCompletionSession::NotificationUpdate {
    void* self;

    int Send() {
        return ::nfs::CodeAt<int(void*, int, void*, int, int)>(0x00848640u)(
            At<void*>(self, 0x8), 0, At<void*>(self, 0x14), 0, 0);
    }

    int PublishIfReady() {
        if (At<int>(self, 0x38) != 2) {
            return -4;
        }
        if (At<int>(self, 0xb8) == 0) {
            Send();
        }
        return 0;
    }
};

int RequestCompletionSession::SetNotificationWord(
    RequestCompletionSession* self, unsigned value, int notify) {
    nfs::leaf::StoreInto<0x4d4u>(At<void*>(self, 0x8), value);
    if (notify == 0) {
        return 0;
    }
    return NotificationUpdate{self}.Send();
}

int RequestCompletionSession::CommitNotificationWord(
    RequestCompletionSession* self, unsigned value) {
    nfs::leaf::StoreInto<0x4dcu>(At<void*>(self, 0x8), value);
    return NotificationUpdate{self}.PublishIfReady();
}

int RequestCompletionSession::NotifyPendingChange(RequestCompletionSession* self) {
    if (self == nullptr) {
        return -4;
    }
    return NotificationUpdate{self}.PublishIfReady();
}

// Pair publication always writes callback before context. Resolving a record
// publishes even a null callback; opening a request publishes only when present.
struct RequestCompletionSession::RequestSink {
    void* self;

    void Attach(void* first, void* second) {
        At<void*>(self, 0x2c) = first;
        At<void*>(self, 0x28) = second;
    }

    int Open(int mode, void* argument) {
        int const flag = mode == 1 ? 1 : 0;
        int const handle = LobbySession::PublishOwnAddress(
            LobbySession::Borrow(At<void*>(self, 0x8)), flag, static_cast<const char*>(argument),
            reinterpret_cast<void*>(&::nfs::net::RequestCompletionSession::Complete),
            self, At<int>(self, 0xb0));
        if (handle == 0) {
            At<int>(self, 0x10) = -1;
            return 0;
        }
        At<int>(self, 0x10) = handle;
        return handle;
    }
};

int RequestCompletionSession::OpenPendingRequest(
    RequestCompletionSession* self, int mode, void* argument, void* first, void* second) {
    if (At<int>(self, 0x10) == -1) {
        return -1;
    }
    RequestSink sink{self};
    if (first != nullptr) {
        sink.Attach(first, second);
    }
    return sink.Open(mode, argument);
}

int RequestCompletionSession::QuerySubject(
    RequestCompletionSession* self, int* flag, void* subject) {
    int box = 0;
    int const answer = ::nfs::CodeAt<int(void*, int*, void*)>(0x008484c0u)(
        At<void*>(self, 0x8), &box, subject);
    *flag = 0;
    if ((box & 1) != 0) {
        *flag = 1;
    }
    return answer != 0 ? -1 : 0;
}

void* RequestCompletionSession::ResolveRequestRecord(
    RequestCompletionSession* self, void* key, void* first, void* second) {
    RequestSink{self}.Attach(first, second);
    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) == nullptr) {
        return nullptr;
    }
    void* const entry =
        ::nfs::net::NetworkNameLookup::FindRecord(
            At<void*>(self, 0x8), static_cast<const char*>(key));
    if (entry == nullptr) {
        return nullptr;
    }
    void* const record = At<void*>(entry, 0x100);
    if (record == nullptr) {
        return nullptr;
    }
    return At<void*>(record, 0x0);
}

} // namespace nfs::net

NFS_BIND_CODE(0x00837910, nfs::net::RequestCompletionSession::SetNotificationWord);
NFS_DIAGNOSTIC_CODE(0x00837910, nfs::net::RequestCompletionSession::SetNotificationWord);

NFS_BIND_CODE(0x00837a20, nfs::net::RequestCompletionSession::CommitNotificationWord);
NFS_DIAGNOSTIC_CODE(0x00837a20, nfs::net::RequestCompletionSession::CommitNotificationWord);

NFS_BIND_CODE(0x00837a70, nfs::net::RequestCompletionSession::NotifyPendingChange);
NFS_DIAGNOSTIC_CODE(0x00837a70, nfs::net::RequestCompletionSession::NotifyPendingChange);

NFS_BIND_CODE(0x00837ab0, nfs::net::RequestCompletionSession::OpenPendingRequest);
NFS_DIAGNOSTIC_CODE(0x00837ab0, nfs::net::RequestCompletionSession::OpenPendingRequest);

NFS_BIND_CODE(0x00837b20, nfs::net::RequestCompletionSession::QuerySubject);
NFS_DIAGNOSTIC_CODE(0x00837b20, nfs::net::RequestCompletionSession::QuerySubject);

NFS_BIND_CODE(0x00837cc0, nfs::net::RequestCompletionSession::ResolveRequestRecord);
NFS_DIAGNOSTIC_CODE(0x00837cc0, nfs::net::RequestCompletionSession::ResolveRequestRecord);
