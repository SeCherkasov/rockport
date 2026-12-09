#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/pending_request.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/session_request_queue.h"
#include "game/memory/runtime_memory.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/net/original_data/objects.h"

namespace nfs::net {
void NFS_THISCALL Release_7900a0(void* self);

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Existing node fields and call profiles from 0x793000 / 0x7932C0.
using FinishRequestFn = void NFS_THISCALL(void* self, int first, int second);
using DestroyRequestFn = void NFS_THISCALL(void* self);

void UnlinkRequest(void* node) {
    void* const next = At<void*>(node, 0x0);
    void* const previous = At<void*>(node, 0x4);
    At<void*>(previous, 0x0) = next;
    At<void*>(next, 0x4) = previous;
}
}  // namespace

// The guard covers channel pumping and submission. Cleanup is normal-path
// policy inherited from 0x793000, without a new exception-unlock policy.
void NFS_THISCALL LobbyCore::ServiceRequests(LobbyCore* self) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    void* const channel = At<void*>(self, 0x38);
    if (channel == nullptr) {
        ::nfs::platform::InterlockedDecrement(counter);
        ::nfs::thread::SystemMutex::Unlock(mutex);
        return;
    }
    SessionRequestQueue::PumpMessages(static_cast<SessionRequestQueue*>(channel));
    SubmitQueuedRequest(self);
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
}

void LobbyCore::SubmitQueuedRequest(LobbyCore* self) {
    char* const ring = reinterpret_cast<char*>(self) + 0x30;
    if (At<void*>(self, 0x40) == nullptr) {
        void* const node = At<void*>(ring, 0x0);
        if (node != ring) {
            UnlinkRequest(node);
            At<void*>(self, 0x40) = node;
            const int id = SessionRequestQueue::SendRequest(
                At<SessionRequestQueue*>(self, 0x38), At<unsigned>(node, 0x08),
                reinterpret_cast<const char*>(At<unsigned>(node, 0x0c)),
                static_cast<SessionRequestQueue::ReplyTarget>(At<unsigned>(node, 0x10)),
                reinterpret_cast<void*>(At<unsigned>(node, 0x14)));
            if (id == -1) {
                void* const back = At<void*>(self, 0x40);
                void* const first = At<void*>(ring, 0x0);
                At<void*>(ring, 0x0) = back;
                At<void*>(first, 0x4) = back;
                At<void*>(back, 0x4) = ring;
                At<void*>(back, 0x0) = first;
                At<void*>(self, 0x40) = nullptr;
                return;
            }
            At<int>(At<void*>(self, 0x40), 0x28) = id;
            if (At<unsigned>(At<void*>(self, 0x40), 0x10) == 0u) {
                ::nfs::CodeAt<FinishRequestFn>(0x00790050u)(self, 0, 1);
            }
        }
    }
}

void NFS_THISCALL LobbyCore::ClearRequests(LobbyCore* self) {
    ReleaseCurrentRequest(self);
    DrainQueuedRequests(self);
}

void LobbyCore::ReleaseCurrentRequest(LobbyCore* self) {
    void* const current = self->field_40;
    if (current != nullptr) {
        const int id = At<int>(current, 0x28);
        if (id != -1) {
            ::nfs::net::SessionRequestQueue::Cancel(
                static_cast<::nfs::net::SessionRequestQueue*>(self->field_38), id);
        }
        void* const node = self->field_40;
        if (node != nullptr) {
            DisposeRequest(node);
        }
        self->field_40 = nullptr;
    }
}

void LobbyCore::DrainQueuedRequests(LobbyCore* self) {
    char* const ring = reinterpret_cast<char*>(self) + 0x30;
    for (void* node = At<void*>(ring, 0x0); node != ring;
         node = At<void*>(ring, 0x0)) {
        UnlinkRequest(node);
        if (node != nullptr) {
            DisposeRequest(node);
        }
    }
}

void NFS_THISCALL LobbyCore::CancelRequest(LobbyCore* self, int id) {
    void* const mutex = reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex));
    long* const counter = reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter));
    ::nfs::thread::SystemMutex::Lock(mutex);
    ::nfs::platform::InterlockedIncrement(counter);
    void* const current = At<void*>(self, 0x40);
    if (current != nullptr && At<int>(current, 0x20) == id) {
        ::nfs::Named<DestroyRequestFn>(&::nfs::net::Release_7900a0)(self);
    } else {
        char* const ring = reinterpret_cast<char*>(self) + 0x30;
        for (void* node = At<void*>(ring, 0x0); node != ring;
             node = At<void*>(node, 0x0)) {
            if (At<int>(node, 0x20) == id) {
                UnlinkRequest(node);
                DisposeRequest(node);
                break;
            }
        }
    }
    ::nfs::platform::InterlockedDecrement(counter);
    ::nfs::thread::SystemMutex::Unlock(mutex);
}

// Shared normal-path node disposal; callers retain their original guards and
// unlink/clear scheduling. No cleanup-on-throw policy is introduced.
void LobbyCore::DisposeRequest(void* node) {
    ::nfs::net::PendingRequest::ReleasePayload(node);
    ::nfs::memory::runtime::Release(node);
}
}  // namespace nfs::net

NFS_BIND_CODE(0x00793000, nfs::net::LobbyCore::ServiceRequests);
NFS_DIAGNOSTIC_CODE(0x00793000, nfs::net::LobbyCore::ServiceRequests);
NFS_BIND_CODE(0x007932C0, nfs::net::LobbyCore::ClearRequests);
NFS_DIAGNOSTIC_CODE(0x007932C0, nfs::net::LobbyCore::ClearRequests);

NFS_BIND_CODE(0x007930F0, nfs::net::LobbyCore::CancelRequest);
NFS_DIAGNOSTIC_CODE(0x007930F0, nfs::net::LobbyCore::CancelRequest);
