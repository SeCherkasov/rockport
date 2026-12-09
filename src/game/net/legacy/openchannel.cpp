#include "game/net/sessions/document_pending_entries.h"
#include "game/net/sessions/request_completion_session.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// OpenChannel, EA library unit 23.

namespace nfs::sweep17 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// The transport backend declines the request without reading its five words.
__attribute__((noipa, no_icf)) int OpenTransportUnavailable(
    void*, void*, unsigned, void*, void*) {
    return -6;
}

}  // namespace

// 0x008381B0. A channel opened towards the entry's peer. It is refused unless
// the entry's flag word carries both bit 4 and bit 0x1000 and the entry is not
// already on screen. The handle 0x00847F70 answers with is stored; a zero
// handle leaves the error pair set.
int OpenChannel_8381b0(void* entry, void* first, void* second) {
    if (entry == nullptr) {
        return -8;
    }
    void* const self = At<void*>(entry, 0x10);
    if (self == nullptr) {
        return -8;
    }

    void* const peer = At<void*>(entry, 0x0);
    const unsigned flags = At<unsigned>(peer, 0xf8);
    if (((flags >> 2) & 1u) == 0 || (flags & 0x1000u) == 0 ||
        ::nfs::net::DocumentPendingEntries::IsShown(static_cast<::nfs::net::DocumentPendingEntries*>(entry)) != 0) {
        return -110;
    }

    if (::nfs::net::RequestCompletionSession::ResolveRequestRecord(
            static_cast<::nfs::net::RequestCompletionSession*>(self), peer, first,
            second) == nullptr) {
        return -8;
    }

    const int handle = OpenTransportUnavailable(
        At<void*>(self, 0x8), peer,
        reinterpret_cast<unsigned>(&::nfs::net::RequestCompletionSession::Complete),
        self, At<void*>(self, 0xb0));
    nfs::net::RequestCompletionSession::PublishHandle(
        static_cast<nfs::net::RequestCompletionSession*>(self), handle);
    if (handle == 0) {
        At<int>(self, 0xc4) = 9;
        At<int>(self, 0xc8) = 0;
    }
    return handle;
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x00847f70, nfs::sweep17::OpenTransportUnavailable);
NFS_DIAGNOSTIC_CODE(0x00847f70, nfs::sweep17::OpenTransportUnavailable);
NFS_BIND_CODE(0x008381b0, nfs::sweep17::OpenChannel_8381b0);
NFS_DIAGNOSTIC_CODE(0x008381b0, nfs::sweep17::OpenChannel_8381b0);
