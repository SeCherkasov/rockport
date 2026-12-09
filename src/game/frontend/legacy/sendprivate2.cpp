#include "game/net/containers/network_name_lookup.h"
#include "game/net/sessions/request_completion_session.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep17 {
int CountEntriesWithFlags_837bf0(void* self, unsigned mask);
}  // namespace nfs::sweep17



// SendPrivate, EA library unit 23.

namespace nfs::net {
void* FieldAt8cc_847b60(const void* object);
}  // namespace nfs::net

namespace nfs::sweep17 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using CountFn = int(void*, unsigned);                             // 0x00837BF0
using Post6Fn = int(void*, void*, unsigned, unsigned, void*, void*);  // 0x00848850

}  // namespace

// 0x008382B0. A message posted to one peer. Kind 3 -- the invitation -- is
// refused once as many of them are outstanding as +0x98 allows.
int SendPrivate_8382b0(void* self, void* key, unsigned kind, void* done,
                       void* context) {
    if (kind == 3u) {
        if (::nfs::Named<CountFn>(&::nfs::sweep17::CountEntriesWithFlags_837bf0)(self, 0x200u) >=
            At<int>(self, 0x98)) {
            return -5;
        }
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

    const int handle = ::nfs::CodeAt<Post6Fn>(0x00848850u)(
        At<void*>(self, 0x8), peer, kind,
        reinterpret_cast<unsigned>(&::nfs::net::RequestCompletionSession::Complete),
        self,
        At<void*>(self, 0xb0));
    At<int>(self, 0x10) = handle != 0 ? handle : -1;
    return handle;
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x008382b0, nfs::sweep17::SendPrivate_8382b0);
NFS_DIAGNOSTIC_CODE(0x008382b0, nfs::sweep17::SendPrivate_8382b0);
