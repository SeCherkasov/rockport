#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/legacy/rideinfo.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// StockPart, EA library unit 03.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007A4B10, 94 bytes. Builds the stock ride (0x310-byte RideInfo on the
// frame) of the player car [[this+0x4]] -- 0x00739A70 with -1,0,0,0,
// 0x005910E0 on [0x0091CF90]+0x10 +0x414, 0x007594A0 -- and answers its
// part in the slot given (0x00739C70, `ret 0x4`, [ride+slot*4+0x48]); the
// caller 0x007B6979 compares eax. Thiscall, `ret 0x4`.
void* NFS_THISCALL StockPart_7a4b10(void* self, int slot) {
    unsigned ride[0xc4];
    static_assert(sizeof(ride) == 0x310);
    ::nfs::frontend::RideInfo::Initialize(
        reinterpret_cast<::nfs::frontend::RideInfo*>(ride), 0xffffffffu, 0, 0, 0);
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10) + 0x414), *At<unsigned*>(self, 0x4),
        0, ride);
    ::nfs::frontend::RideInfo::ApplyDefaultParts(
        reinterpret_cast<::nfs::frontend::RideInfo*>(ride));
    return RideInfo::PartAt(reinterpret_cast<const RideInfo*>(ride), static_cast<unsigned>(slot));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a4b10, nfs::frontend::StockPart_7a4b10);
NFS_DIAGNOSTIC_CODE(0x007a4b10, nfs::frontend::StockPart_7a4b10);
