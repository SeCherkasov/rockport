#include "game/net/sessions/pending_request.h"

#include "core/hook.h"
#include "game/memory/release_transport.h"

namespace nfs::net {

void NFS_THISCALL PendingRequest::ReleasePayload(void* request) {
    void* const payload = *reinterpret_cast<void* volatile*>(
        static_cast<unsigned char*>(request) + 0x0c);
    if (payload != nullptr) {
        // The original free relay has no effect on the request or its field.
        ::nfs::memory::runtime::ReleaseUnspecified(payload);
    }
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0078fbc0, nfs::net::PendingRequest::ReleasePayload);
NFS_DIAGNOSTIC_CODE(0x0078fbc0, nfs::net::PendingRequest::ReleasePayload);
