#include "game/memory/allocation/heap.h"
#include "game/string/byte_string.h"
#include <cstdarg>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::net {
int Disconnect_848c80(void* session);;
using Disconnect_848c80Fn = int(void* session);;
}  // namespace nfs::net

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void TearDownSession_847850(void* session);
}  // namespace nfs::audio
namespace nfs::net {
void Destroy_8519a0(void* record);
}  // namespace nfs::net



// Bodies of EA library unit 25 that have no file of their own yet.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x008447D0, 46 bytes. Stores the third and fourth arguments at +0x14 and
// +0x18, then tail-jumps to 0x00856410 (cdecl, four words) with the word
// at +0x1C, the second argument and two zeros in place of its own
// arguments, answering what it answers. cdecl, ret.
using Forward8447d0Fn = unsigned(unsigned first, unsigned second,
                                 unsigned third, unsigned fourth);

unsigned Forward_8447d0(void* self, unsigned second, unsigned third,
                        unsigned fourth) {
    At<unsigned>(self, 0x14) = third;
    At<unsigned>(self, 0x18) = fourth;
    return CodeAt<Forward8447d0Fn>(0x00856410u)(At<unsigned>(self, 0x1c),
                                                second, 0u, 0u);
}

}  // namespace nfs::net

namespace nfs::net {
// 0x00847B70, 81 bytes. Validates a name: null or empty, or containing
// '/' or '@', answers -3; so does a '.' unless +0x20 of the owner is set.
// strchr is 0x007C97C0. cdecl, `ret`; callers 0x00847C0D and 0x00847FC2
// test eax.

int CheckName_847b70(void* owner, const char* name) {
    if (name == nullptr || *name == 0) {
        return -3;
    }
    if (::nfs::str::bytes::Find(name, 0x2f) != nullptr) {
        return -3;
    }
    if (::nfs::str::bytes::Find(name, 0x40) != nullptr) {
        return -3;
    }
    if (At<unsigned>(owner, 0x20) == 0u &&
        ::nfs::str::bytes::Find(name, 0x2e) != nullptr) {
        return -3;
    }
    return 0;
}

}  // namespace nfs::net

namespace nfs::net {
// 0x008484C0, 67 bytes. Reports a session's name and flags: the name at
// +0x6C4 copied bounded to 0xFF (0x007C64E0) when `name` is not null,
// the flags +0x8C4 stored when `flags` is not null. cdecl, `ret`;
// answers -1 when flag 0x100 is set, else 0.
int Describe_8484c0(void* session, char* name, unsigned* flags) {
    if (name != nullptr) {
        ::nfs::str::bytes::CopyPadded(
            name, static_cast<const char*>(session) + 0x6c4, 0xffu);
    }
    if (flags != nullptr) {
        *flags = At<unsigned>(session, 0x8c4);
    }
    return (At<unsigned>(session, 0x8c4) & 0x100u) != 0u ? -1 : 0;
}

}  // namespace nfs::net

namespace nfs::net {
// 0x008491C0, 64 bytes. Closes a session: the attachment at +0x08 is
// released through its own routine at +0x0C (cdecl, the attachment) and
// cleared, then 0x00847850, 0x00848C80 and 0x00847850 again on the
// session, 0x008519A0 on +0x0C and 0x0078AF60 on the session. cdecl,
// `ret`.
using Release8491c0Fn = void(void* attachment);
using Step8491c0Fn = void (void* target);
// 0x00848C80 answers in eax; the named seats drop it.
using Step848c80Fn = int(void* target);

void Close_8491c0(void* session) {
    void* const attachment = At<void*>(session, 0x8);
    if (attachment != nullptr) {
        At<Release8491c0Fn*>(attachment, 0xc)(attachment);
        At<void*>(session, 0x8) = nullptr;
    }
    ::nfs::Named<Step8491c0Fn>(&::nfs::audio::TearDownSession_847850)(session);
    ::nfs::Named<::nfs::net::Disconnect_848c80Fn>(&::nfs::net::Disconnect_848c80)(session);
    ::nfs::Named<Step8491c0Fn>(&::nfs::audio::TearDownSession_847850)(session);
    ::nfs::Named<Step8491c0Fn>(&::nfs::net::Destroy_8519a0)(At<void*>(session, 0xc));
    ::nfs::memory::HeapFree(session);
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008447d0, nfs::net::Forward_8447d0);
NFS_DIAGNOSTIC_CODE(0x008447d0, nfs::net::Forward_8447d0);
NFS_BIND_CODE(0x00847b70, nfs::net::CheckName_847b70);
NFS_DIAGNOSTIC_CODE(0x00847b70, nfs::net::CheckName_847b70);
NFS_BIND_CODE(0x008484c0, nfs::net::Describe_8484c0);
NFS_DIAGNOSTIC_CODE(0x008484c0, nfs::net::Describe_8484c0);
NFS_BIND_CODE(0x008491c0, nfs::net::Close_8491c0);
NFS_DIAGNOSTIC_CODE(0x008491c0, nfs::net::Close_8491c0);
