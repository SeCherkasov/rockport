#include "game/net/link/reporting_runtime.h"
#include "game/net/sessions/session_ring_owner.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::net {
int NFS_THISCALL Publish_78b090(void* , void* sink, const void* record, int length, int flag);
void* NFS_THISCALL Entry_78c380(void* self, int index);
}  // namespace nfs::net
namespace nfs::sweep13 {
}  // namespace nfs::sweep13
namespace nfs::world {
}  // namespace nfs::world



// PublishEntry, EA library unit 02.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0079F400, 72 bytes. Publishes a record for session entry `index`: the
// entry comes from the session singleton (0x0079F090, cdecl, no words;
// 0x0078C380, thiscall, `ret 0x4` -- its word is the one pushed before the
// singleton call), and only an entry in state 3 (+0x88) is published:
// the record's length (0x00732E00, thiscall, answers through _ftol) and
// Publish (0x0078B090, thiscall on 0x009B42A4, `ret 0x10`) with the
// entry's sink +0x9C and `flag`, pushed before the length call. The second
// word is not read. Cdecl, `ret`; answers Publish's answer, else the entry.
using Singleton79f400Fn = void*();
using Entry79f400Fn = void* NFS_THISCALL(void* self, int index);
using Length79f400Fn = int NFS_THISCALL(const void* record);
using Publish79f400Fn = int NFS_THISCALL(void* self, void* sink,
                                         const void* record, int length,
                                         int flag);

unsigned PublishEntry_79f400(int index, unsigned /*unused*/,
                             const void* record, int flag) {
    void* const session = ::nfs::net::ReportingRuntime::Global();
    void* const entry = ::nfs::Named<Entry79f400Fn>(&::nfs::net::Entry_78c380)(session, index);
    if (entry == nullptr || At<int>(entry, 0x88) != 3) {
        return reinterpret_cast<unsigned>(entry);
    }
    const int length = ::nfs::CodeAt<Length79f400Fn>(0x00732e00u)(record);
    return static_cast<unsigned>(::nfs::Named<Publish79f400Fn>(&::nfs::net::Publish_78b090)(
        reinterpret_cast<void*>(::nfs::net::SessionRingOwner::GlobalAddress()), At<void*>(entry, 0x9c), record,
        length, flag));
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0079f400, nfs::net::PublishEntry_79f400);
NFS_DIAGNOSTIC_CODE(0x0079f400, nfs::net::PublishEntry_79f400);
