#include "game/lua/strings/packed_text_sequences.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::lua {
// Native first/second pointers arrive in EAX/ECX; EDX is unused.
int NFS_REGPARM3 Compare_6081c0(const InternedString* first, unsigned,
                              const InternedString* second) {
    return PackedTextSequences::Compare(first, second);
}

int Find_6085f0(const char* name, const char* const* names) {
    return PackedTextSequences::FindName(name, names);
}
}  // namespace nfs::lua

NFS_BIND_CODE(0x006081c0, nfs::lua::Compare_6081c0);
NFS_DIAGNOSTIC_CODE(0x006081c0, nfs::lua::Compare_6081c0);
NFS_BIND_CODE(0x006085f0, nfs::lua::Find_6085f0);
NFS_DIAGNOSTIC_CODE(0x006085f0, nfs::lua::Find_6085f0);
