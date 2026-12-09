#include "game/string/escaped_fields.h"
#include "game/net/parameters/parameter_lookup.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Reading up to four room names out of a reply line. The line arrives in
// ebx, which no calling convention says, so the entry is a TAKE thunk.

namespace nfs::net {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x00835920, 88 bytes. For each of four rooms of 0x20 bytes, finds the
// named value in the line again (0x0083A670) and takes its i-th field
// separated by ',' into the room, with the empty string at 0x00890978 as the
// fallback (0x0083C140); a field answer below one stops the walk. The count
// of rooms read goes to +0x80 of the run. The original's eax differs between
// the two exits, and its only caller (0x00835E00) does not read it. Line in
// ebx, two stack words, cdecl, bare `ret`.
void ReadRooms_835920Body(const char* line, char* rooms, const char* name) {
    char* room = rooms;
    int i = 0;
    for (; i < 4; ++i, room += 0x20) {
        const char* const value =
            ::nfs::net::ParameterLookup::Find(line, name);
        if (str::EscapedFields(value, ',').Read(
                i, room, 0x20, reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel))) < 1) {
            break;
        }
    }
    At<int>(rooms, 0x80) = i;
}

}  // namespace

NFS_TAKE_EBX_CDECL_R(2, void, ReadRooms_835920, (char*, const char*),
                     ReadRooms_835920Body)

}  // namespace nfs::net

NFS_BIND_CODE(0x00835920, nfs::net::ReadRooms_835920);
NFS_DIAGNOSTIC_CODE(0x00835920, nfs::net::ReadRooms_835920);
