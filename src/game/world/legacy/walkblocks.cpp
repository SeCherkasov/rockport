#include "game/world/roads/trackpathmanager.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/collision/wcollisionassets.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::shape24 {

// A walk over blocks that carry their own length at +4 and start eight bytes
// in. Nothing is read out of them and the answer is always true: what the walk
// is for is not visible from here.
bool WalkBlocks_6be460(const void* base) {
    const unsigned char* const first = static_cast<const unsigned char*>(base);
    const unsigned char* const last =
        first + *reinterpret_cast<const unsigned*>(first + 4) + 8;
    const unsigned char* cursor = first + 8;
    while (cursor < last) {
        cursor += *reinterpret_cast<const unsigned*>(cursor + 4) + 8;
    }
    return true;
}

}  // namespace nfs::shape24

NFS_BIND_CODE(0x006be460, nfs::shape24::WalkBlocks_6be460);
NFS_DIAGNOSTIC_CODE(0x006be460, nfs::shape24::WalkBlocks_6be460);
NFS_BIND_CODE(0x006be490, nfs::shape24::WalkBlocks_6be460);
NFS_DIAGNOSTIC_CODE(0x006be490, nfs::shape24::WalkBlocks_6be460);
NFS_BIND_CODE(0x0064ad80, nfs::world::WCollisionAssets::HandleLoadMessage);
NFS_DIAGNOSTIC_CODE(0x0064ad80, nfs::world::WCollisionAssets::HandleLoadMessage);
NFS_BIND_CODE(0x0064adb0, nfs::world::WCollisionAssets::HandleUnloadMessage);
NFS_DIAGNOSTIC_CODE(0x0064adb0, nfs::world::WCollisionAssets::HandleUnloadMessage);
namespace nfs::shape27 {

// One object reset, one table of a thousand and twenty-four bytes emptied, and
// then out through a jump: the last call's answer is this one's.
template <unsigned Tail>
void* ResetThenClearThenTail() {
    ::nfs::world::TrackPathManager::Get().ClearBarrierFlags();
    ::nfs::ZeroWordsBlock(::nfs::world::VisibleSectionManager::Shared().field_6430, 0x100u);
    return CodeAt<void*()>(Tail)();
}

// The name of a code, three of them, everything else sharing the last.
template <auto One, auto Zero, auto Other>
const char* NameOfCode(int code) {
    if (code == 1) { return reinterpret_cast<const char*>(One.Address()); }
    return reinterpret_cast<const char*>(code == 0 ? Zero.Address() : Other.Address());
}

}  // namespace nfs::shape27

NFS_BIND_CODE(0x00659640,
    nfs::shape27::ResetThenClearThenTail<0x72c660u>);
NFS_DIAGNOSTIC_CODE(0x00659640,
    nfs::shape27::ResetThenClearThenTail<0x72c660u>);
NFS_BIND_CODE(0x00768c40,
    nfs::shape27::NameOfCode<
        NFS_COPY_LOCATION(rdata_008B5BDC), NFS_COPY_LOCATION(sharedZeroSentinel),
        NFS_COPY_LOCATION(rdata_008B5BB8)>);
NFS_DIAGNOSTIC_CODE(0x00768c40,
    nfs::shape27::NameOfCode<
        NFS_COPY_LOCATION(rdata_008B5BDC), NFS_COPY_LOCATION(sharedZeroSentinel),
        NFS_COPY_LOCATION(rdata_008B5BB8)>);
