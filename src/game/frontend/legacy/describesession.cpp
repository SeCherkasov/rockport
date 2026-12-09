#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::net {
unsigned NFS_THISCALL SelectionOrNone_78b380(void* self);;
using SelectionOrNone_78b380Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::net
namespace nfs::str {
char* CopyN(char* dst, const char* src, unsigned count);;
using CopyNFn = char*(char* dst, const char* src, unsigned count);;
}  // namespace nfs::str

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
void ShowTerms_796520();
}  // namespace nfs::frontend
namespace nfs::net {
void* OnceObject_794790();
}  // namespace nfs::net
namespace nfs::str {
}  // namespace nfs::str



namespace nfs::frontend {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00512710 -- answer which of eight strings describes the current session,
// and along the way copy the two driver names out of the profile when the
// session is a head-to-head one.
//
// thiscall, no stack arguments, bare `ret`, and the answer is the *contents*
// of one of the globals at 0x008F325C..0x008F3280 -- a pointer each -- not
// their addresses. One path answers a null.
//
//     [self+0x04]   which side of a two-player session this is
//     [self+0x0C]   set when the session is already the head-to-head one
//     [self+0x0F]   set when the session is being left
//
// Both 0x0056E320 and 0x0056E360 are thiscall with no stack arguments; their
// receiver is the sub-object at +0x134 of the profile the *pointer* at
// 0x0091CF90 names. The `push 0x10` that stands between them and the bStrNCpy
// below is bStrNCpy's third argument, pushed early -- the single `add esp,0xc`
// afterwards accounts for exactly three words.
void* NFS_THISCALL DescribeSession_512710(void* self) {
    using SessionFn = void*();
    using LiveFn = unsigned char NFS_THISCALL(void* session);
    using KindFn = unsigned NFS_THISCALL (void* session);
    using RefreshFn = void();
    using NameFn = char* NFS_THISCALL(void* profile);
    using CopyFn = char* (char* destination, const char* source, unsigned size);

    void* const session = ::nfs::Named<SessionFn>(&::nfs::net::OnceObject_794790)();
    if (::nfs::CodeAt<LiveFn>(0x0078b350u)(session) != 1) {
        return NFS_OBJ(data_008F3280);
    }

    const int kind = ::nfs::Named<::nfs::net::SelectionOrNone_78b380Fn>(&::nfs::net::SelectionOrNone_78b380)(session);
    if (kind == 1) {
        return NFS_OBJ(data_008F325C);
    }
    if (kind == 2) {
        if (At<unsigned char>(self, 0x0c) != 1) {
            if (At<unsigned char>(self, 0x0f) == 1) {
                return NFS_OBJ(data_008F3274);
            }
            const unsigned side = At<unsigned>(self, 0x04);
            if (side == 0) {
                return NFS_OBJ(data_008F3268);
            }
            if (side != 1) {
                return NFS_OBJ(data_008F3280);
            }
            return NFS_OBJ(data_008F327C);
        }
    } else if (kind == 3) {
        ::nfs::Named<RefreshFn>(&::nfs::frontend::ShowTerms_796520)();
        return NFS_OBJ(data_008F3260);
    } else if (kind != 5) {
        return nullptr;
    }

    unsigned char* const profile_a = Global<unsigned char*>(NFS_AT(bss_0091CF90));
    char* const names_a = Global<char*>(NFS_AT(bss_0091CA68));
    ::nfs::Named<::nfs::str::CopyNFn>(&::nfs::str::CopyN)(
        names_a + 0x13,
        ::nfs::CodeAt<NameFn>(0x0056e320u)(profile_a + 0x134), 0x10);

    unsigned char* const profile_b = Global<unsigned char*>(NFS_AT(bss_0091CF90));
    char* const names_b = Global<char*>(NFS_AT(bss_0091CA68));
    ::nfs::Named<::nfs::str::CopyNFn>(&::nfs::str::CopyN)(
        names_b + 0x27,
        ::nfs::CodeAt<NameFn>(0x0056e360u)(profile_b + 0x134), 0x10);

    return NFS_OBJ(data_008F3264);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00512710, nfs::frontend::DescribeSession_512710);
NFS_DIAGNOSTIC_CODE(0x00512710, nfs::frontend::DescribeSession_512710);
