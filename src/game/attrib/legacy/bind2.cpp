#include "core/hook.h"
#include "core/original.h"

// zGameplay.obj: two five-byte relays into the attribute counters of
// attrib/bind.cpp (ValueCount<Key>). 0x005DCF90 is reached from 0x0062C2D0
// (GRaceBin::GetBaselineUnlockCount in the reference map); nothing refers
// to 0x005DCF80.

namespace nfs::attrib {

// 0x005D9EE0 and 0x005D96A0 (attrib/bind.cpp, ValueCount<0xB671ABB6> and
// ValueCount<0xBAF89280>): thiscall -- ecx goes on untouched into
// Attrib::Instance::Get -- bare `ret`; answer the length of the attribute.
using Count5dcf80Fn = unsigned NFS_THISCALL(void* self);

// 0x005DCF80, 5 bytes. `jmp 0x005D9EE0`. Thiscall, `ret`.
unsigned NFS_THISCALL Count_5dcf80(void* self) {
    return ::nfs::CodeAt<Count5dcf80Fn>(0x005d9ee0u)(self);
}

// 0x005DCF90, 5 bytes. `jmp 0x005D96A0`. Thiscall, `ret`.
unsigned NFS_THISCALL Count_5dcf90(void* self) {
    return ::nfs::CodeAt<Count5dcf80Fn>(0x005d96a0u)(self);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x005dcf80, nfs::attrib::Count_5dcf80);
NFS_DIAGNOSTIC_CODE(0x005dcf80, nfs::attrib::Count_5dcf80);
NFS_BIND_CODE(0x005dcf90, nfs::attrib::Count_5dcf90);
NFS_DIAGNOSTIC_CODE(0x005dcf90, nfs::attrib::Count_5dcf90);
