#include "core/field.h"
#include "game/frontend/legacy/frontendrecordprefixes.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// A player's car record through the front-end database (the object
// 0x0091CF90 points at, user profiles at +0x10 and +0x14, each with its
// FEPlayerCarDB at +0x414); belongs next to frontend/feplayercardb.cpp.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0056ECC0 FEPlayerCarDB::GetCarRecordByHandle: thiscall, `ret 0x4`.
using Record7a1990Fn = void* NFS_THISCALL(void* database, unsigned handle);

// 0x007A1990, 51 bytes. For player 0 or 1 the car database at +0x414 of
// the profile at +0x10 + 4 * player is asked for the record of `handle`;
// any other player asks with a null database. Thiscall, `ret 0x8`.
void* NFS_THISCALL CarRecord_7a1990(void* self, int player,
                                    unsigned handle) {
    if (player >= 0 && player < 2) {
        unsigned char* const profile =
            static_cast<FrontendProfileSlotsPrefix*>(self)
                ->profiles_10[static_cast<unsigned>(player)];
        return ::nfs::CodeAt<Record7a1990Fn>(0x0056ecc0u)(profile + 0x414,
                                                          handle);
    }
    return ::nfs::CodeAt<Record7a1990Fn>(0x0056ecc0u)(nullptr, handle);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a1990, nfs::frontend::CarRecord_7a1990);
NFS_DIAGNOSTIC_CODE(0x007a1990, nfs::frontend::CarRecord_7a1990);
