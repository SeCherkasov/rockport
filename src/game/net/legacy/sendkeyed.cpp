#include "game/net/containers/network_name_lookup.h"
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



// SendKeyed, EA library unit 23.

namespace nfs::net {
int IsClear_838160(const void* owner);
void* FieldAt8cc_847b60(const void* object);
}  // namespace nfs::net

namespace nfs::sweep17 {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

using CountFn = int(void*, unsigned);                             // 0x00837BF0
using Post5Fn = int(void*, const char*, unsigned, void*, void*);  // 0x00847E10

// ---------------------------------------------------------------------------
// The two moves the original writes as instructions rather than as calls.

// The zero fills of 0x008361F0 (0x23B words) and 0x00839610 (0x47 words).
// Written as one instruction because at -O3 any loop here turns into a call to
// memset, and the original makes no call there.
inline void ZeroWords(void* destination, unsigned count) {
    __asm__ volatile("rep stosl"
                     : "+D"(destination), "+c"(count)
                     : "a"(0u)
                     : "memory", "cc");
}

}  // namespace

// 0x00839610. A message posted under a key of its own. It is refused when the
// peer already carries bit 0x2000000, and refused again when the peer is not
// clear, does not carry bit 0x200, and the count of that kind has reached
// +0x90. The 0x11C bytes of local the request is built in are cleared first
// and the key copied into their front.
int SendKeyed_839610(void* self, void* key, void* first, void* second) {
    if (At<int>(self, 0xc) == 5) {
        return -110;
    }

    bool crowded = true;
    if (nfs::net::FieldAt8cc_847b60(At<void*>(self, 0x8)) != nullptr) {
        void* const entry =
            ::nfs::net::NetworkNameLookup::FindRecord(
                At<void*>(self, 0x8), static_cast<const char*>(key));
        if (entry != nullptr) {
            void* const record = At<void*>(entry, 0x100);
            if (record != nullptr) {
                const unsigned flags =
                    At<unsigned>(At<void*>(record, 0x0), 0xf8);
                if ((flags & 0x2000000u) != 0) {
                    return -2;
                }
                if (nfs::net::IsClear_838160(record) == 0 &&
                    (flags & 0x200u) == 0) {
                    crowded = false;
                }
            }
        }
    }
    if (crowded) {
        if (::nfs::Named<CountFn>(&::nfs::sweep17::CountEntriesWithFlags_837bf0)(self, 0xc0004u) >=
            At<int>(self, 0x90)) {
            return -5;
        }
    }

    unsigned request[0x47];
    ZeroWords(request, 0x47u);
    char* const buffer = reinterpret_cast<char*>(request);

    ::nfs::net::RequestCompletionSession::ResolveRequestRecord(
        static_cast<::nfs::net::RequestCompletionSession*>(self), key, first, second);
    ::nfs::str::bytes::CopyPadded(buffer, static_cast<const char*>(key), 0x21u);

    const int handle = ::nfs::CodeAt<Post5Fn>(0x00847e10u)(
        At<void*>(self, 0x8), buffer,
        reinterpret_cast<unsigned>(&::nfs::net::RequestCompletionSession::Complete),
        self,
        At<void*>(self, 0xb0));
    At<int>(self, 0x10) = handle != 0 ? handle : -1;
    return handle;
}

}  // namespace nfs::sweep17

NFS_BIND_CODE(0x00839610, nfs::sweep17::SendKeyed_839610);
NFS_DIAGNOSTIC_CODE(0x00839610, nfs::sweep17::SendKeyed_839610);
