#include "game/net/rooms/request_storage.h"
#include "game/net/sessions/pending_request.h"
#include "game/string/string.h"
#include "game/net/rooms/lobbycore.h"
#include "game/net/sessions/pending_request_list.h"
#include "game/net/accounts/persona_deletion_request.h"
#include "game/memory/runtime_memory.h"
#include "game/net/parameters/escaped_parameter.h"
#include "game/thread/system_mutex.h"
#include "platform/threads.h"
#include "core/hook.h"
#include "game/net/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { int Compare(const char* left, const char* right); }
namespace nfs::net {
void* OnceObject_794790();
void NFS_THISCALL Remove_78b530(void* self, const char* text);
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using TableFn = void*();
using CompareFn = int(const char*, const char*);
using RemoveFn = void NFS_THISCALL(void*, const char*);
using CallbackFn = void(void*, void*);

void TakeLock() {
    ::nfs::thread::SystemMutex::Lock(
        reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
    ::nfs::platform::InterlockedIncrement(
        reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
}
void DropLock() {
    ::nfs::platform::InterlockedDecrement(
        reinterpret_cast<long*>(NFS_AT(lobbyRequestCounter)));
    ::nfs::thread::SystemMutex::Unlock(
        reinterpret_cast<void*>(NFS_AT(lobbyRequestMutex)));
}
void ClearText(char* text) {
    text[0] = '\0';
    void* tail = text + 1;
    unsigned words = 0xf;
    __asm__ volatile("rep stosl\n\t"
                     "stosw\n\t"
                     "stosb"
                     : "+D"(tail), "+c"(words)
                     : "a"(0)
                     : "memory");
}
} // namespace

// Borrowed directory names: +4 from the provider, stride 0x20, signed
// count at names+0x80. No array extent or pending-name capacity is inferred.
struct PersonaDeletionRequest::Request {
    char* pendingName;
    const char* name;
    unsigned char* names;
    int index;

    bool FindName() {
        unsigned char* const table = static_cast<unsigned char*>(
            ::nfs::Named<TableFn>(&::nfs::net::OnceObject_794790)());
        names = table + 4;
        int count = At<int>(table, 0x84);
        index = 0;
        unsigned char* cursor = names;
        if (count > 0) {
            for (;;) {
                if (::nfs::Named<CompareFn>(&::nfs::str::Compare)(
                        name, reinterpret_cast<const char*>(cursor)) == 0) {
                    return true;
                }
                count = At<int>(names, 0x80);
                ++index;
                cursor += 0x20;
                if (index >= count) {
                    break;
                }
            }
        }
        return false;
    }

    int PostAndRemember(char* text, void* first, void* second) {
        ClearText(text);
        ::nfs::net::PutEscapedParameter(
            text, 0x40, reinterpret_cast<const char*>(NFS_AT(rdata_008B6D40)), name);
        void* const owner = ::nfs::net::LobbyCore::Global();
        const int answer = ::nfs::net::PendingRequestList::AllocateAndLink(
            owner, 0x64706572u, text,
            reinterpret_cast<unsigned>(&PersonaDeletionRequest::Complete), pendingName,
            reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second), 0);
        if (answer > 0) {
            ::nfs::str::Copy(pendingName,
                reinterpret_cast<const char*>(
                    names + 0x20u * static_cast<unsigned>(index)));
        }
        return answer;
    }
};

int NFS_THISCALL PersonaDeletionRequest::Start(
    char* pendingName, const char* name, void* first, void* second) {
    TakeLock();
    if (name == nullptr || name[0] == '\0' || pendingName[0] != '\0') {
        DropLock();
        return -1;
    }
    Request request{pendingName, name, nullptr, 0};
    if (!request.FindName()) {
        DropLock();
        return -1;
    }
    char text[0x40];
    const int answer = request.PostAndRemember(text, first, second);
    DropLock();
    return answer;
}

struct PersonaDeletionRequest::Reply {
    void* record;
    char* pendingName;

    void RemoveAcceptedName() {
        if (At<int>(record, 0xc) == 0) {
            void* const session = ::nfs::Named<TableFn>(
                &::nfs::net::OnceObject_794790)();
            ::nfs::Named<RemoveFn>(&::nfs::net::Remove_78b530)(session, pendingName);
        }
        pendingName[0] = 0;
    }

    void FinishPendingJob() {
        void* const owner = ::nfs::net::LobbyCore::Global();
        void* const job = At<void*>(owner, 0x40);
        if (job == nullptr) {
            return;
        }
        CallbackFn* const callback = At<CallbackFn*>(job, 0x18);
        if (callback != nullptr) {
            callback(record, At<void*>(job, 0x1c));
        }
        void* const pending = At<void*>(owner, 0x40);
        if (pending != nullptr) {
            ::nfs::net::PendingRequest::ReleasePayload(pending);
            ::nfs::memory::runtime::Release(pending);
        }
        At<void*>(owner, 0x40) = nullptr;
    }
};

void PersonaDeletionRequest::Complete(void* unused, void* record, char* pendingName) {
    static_cast<void>(unused);
    Reply reply{record, pendingName};
    reply.RemoveAcceptedName();
    reply.FinishPendingJob();
}
} // namespace nfs::net

NFS_BIND_CODE(0x00798fe0, nfs::net::PersonaDeletionRequest::Start);
NFS_DIAGNOSTIC_CODE(0x00798fe0, nfs::net::PersonaDeletionRequest::Start);
NFS_BIND_CODE(0x00796cc0, nfs::net::PersonaDeletionRequest::Complete);
NFS_DIAGNOSTIC_CODE(0x00796cc0, nfs::net::PersonaDeletionRequest::Complete);
