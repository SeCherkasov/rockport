#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/object_index_storage.h"
#include "game/world/roads/wroadnav.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {

long double TableAngleScrubbed(float first, float second);
}  // namespace nfs::math
namespace nfs::sweep04 {
void NFS_THISCALL WRoadNav_SetCookieTrail(void* self, unsigned char flag);
}  // namespace nfs::sweep04
namespace nfs::sweep13 {
void NFS_THISCALL Destructor_76e220(void* self);
void* NFS_THISCALL Constructor_77b9e0(void* self);
}  // namespace nfs::sweep13



// The span in front of the first entry, one function at 0x0044DA10.
//
// A bare `ret` at all three exits and ecx written (0x0044DA39 or 0x0044DA3D)
// before it is ever read, so cdecl. Two stack arguments, and the frame says
// where they are: the SEH registration takes twelve bytes and `sub esp,0x368`
// the rest, so the reads at [esp+0x384] and [esp+0x388] with eight bytes of
// arguments still pushed are the two words above the return address. The
// first is a three-float place to fill, the second one float.
//
// It takes the first entry of the global list at 0x0092CD7C, asks it for its
// subject (slot 0x04) and the subject for its placement (slot 0x64, a
// four-by-four). Out of that it hands back the heading -- one less the table
// angle of the first row's x and z, and a quarter turn on top -- and the
// placement's own translation. Then it runs a lookup from that place along
// that row through 0x007862D0 and, if the lookup found something, replaces
// the place it just handed back with the middle of the two points the lookup
// left in its record.
//
// The length of the span between those two points is worked out in full and
// then thrown away: 0x0044DC0D pops the answer of 0x005C5E80 without storing
// it. The call is kept because the original makes it -- `make calls` counts
// callees, and a square root that is not taken is a callee we would be
// missing -- and because it is the only thing that reads the difference.
//
// The count at 0x0092CD84 is read and, when it is zero, ecx is set to nought
// at 0x0044DA3D and dereferenced at 0x0044DA3F all the same. That is the
// original's own arrangement, not a transcription slip, and it is written
// here as it stands: the list is never empty on this path.
//
// The record the lookup fills is the object built at [esp+0x84] by
// 0x0077B9E0 and taken down by 0x0076E220. Its size is not written anywhere,
// but the frame bounds it: it is the topmost local, it starts 0x80 into a
// frame of 0x368, and the twelve bytes above that are the SEH record. So it
// is at most 0x2E8 bytes, and 0x2E8 is what is reserved. Unwinding is not
// reproduced -- the module is built `-fno-exceptions` -- and the two writes
// to the state word at [esp+0x374] are scaffolding, not game state.
//
// All seven addresses this reaches with `call rel32` are addresses we have
// replaced, so all seven go through `CodeAt`: a call by name would reach our
// copy even on an address the module has yielded to a neighbouring plugin.
//
// One width note. Everything between the two points stays on the register
// stack: the differences are never stored, so they are wide, while the three
// middles and the squared length are each written to four bytes before they
// are used again and so are narrow. That is written out the same way here.
//
// It sits with the road graph because that is what it asks: the lookup at
// 0x007862D0 and the record 0x0077B9E0 builds for it are the same pair
// seatonlink.cpp and seatworldpoint.cpp already work through.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T Global(unsigned address) {
    return *reinterpret_cast<const T*>(address);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// One wide operand is what makes an operation wide; see geom10.cpp.
inline long double Wide(float value) { return value; }

using FetchFn = void*(NFS_THISCALL*)(void*);
using FillFn = void(NFS_THISCALL*)(void*, float*);

using AngleFn = long double(float first, float second);
using RootFn = long double(float value);
using MakeFn = void* NFS_THISCALL(void* self);
using DropFn = void NFS_THISCALL(void* self);
using FlagFn = void NFS_THISCALL(void* self, unsigned char flag);

}  // namespace

// 0x0044DA10.
bool ChooseArrestLocation(float* place, float* heading) {
    // 0x0044DA1E.
    void* entry = nullptr;
    if (Global<unsigned>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::CountOffset(1u))) != 0u) {
        entry = *Global<void**>(::nfs::sim::ObjectIndexStorage::Address(::nfs::sim::ObjectIndexStorage::WordsOffset(1u)));
    }

    // 0x0044DA3F. The null of the empty list is dereferenced here too.
    void* const subject = At<FetchFn>(At<void*>(entry, 0x0), 0x4)(entry);
    if (subject == nullptr) {
        return false;  // 0x0044DA46
    }

    // 0x0044DA56.
    float placement[16];
    At<FillFn>(At<void*>(subject, 0x0), 0x64)(subject, placement);

    // 0x0044DA67. The first row, kept for the lookup.
    float along[3];
    along[0] = placement[0];
    along[1] = placement[1];
    along[2] = placement[2];

    // 0x0044DA73. The arguments go down x first and z second, which is the
    // order 0x005CB5D0 takes them in.
    const float angle =
        ::nfs::Named<AngleFn>(&::nfs::math::TableAngleScrubbed)(placement[0], placement[2]);
    *heading = (Constant(NFS_AT_INT(sharedUnitAndBaseInterface)) - Wide(angle)) + Constant(NFS_AT_INT(sharedFloatQuarter));

    // 0x0044DAA1. The placement's translation.
    place[0] = placement[12];
    place[1] = placement[13];
    place[2] = placement[14];

    // 0x0044DAAD. The lookup's record, bounded by the frame; see above.
    alignas(8) unsigned char record[0x2e8];
    void* const probe = record;
    ::nfs::Named<MakeFn>(&::nfs::sweep13::Constructor_77b9e0)(probe);
    ::nfs::Named<FlagFn>(&::nfs::sweep04::WRoadNav_SetCookieTrail)(probe, 1);
    ::nfs::world::WRoadNav::SetPathPolicy(
        static_cast<::nfs::world::WRoadNav*>(probe), 0);

    At<int>(probe, 0x78) = 2;  // 0x0044DAF1
    ::nfs::world::WRoadNav::InitializeAtPoint(
        reinterpret_cast<::nfs::world::WRoadNav*>(probe), reinterpret_cast<unsigned>(place),
        reinterpret_cast<unsigned>(&along[0]), 1u, 0u);

    // 0x0044DB01. The lookup clears this byte when it finds nothing.
    if (At<unsigned char>(probe, 0x50) == 0) {
        ::nfs::Named<DropFn>(&::nfs::sweep13::Destructor_76e220)(probe);
        return false;
    }

    // 0x0044DB3B. The two ends of what was found.
    const float* const first =
        reinterpret_cast<const float*>(record + 0xb0);
    const float* const second =
        reinterpret_cast<const float*>(record + 0xa4);

    const float middleX = (Wide(first[0]) + second[0]) * Constant(NFS_AT_INT(sharedGeneralHalf));
    const float middleY = (Wide(first[1]) + second[1]) * Constant(NFS_AT_INT(sharedGeneralHalf));
    const float middleZ = (Wide(first[2]) + second[2]) * Constant(NFS_AT_INT(sharedGeneralHalf));

    // 0x0044DBCD. These never leave the register stack.
    const long double spanX = Wide(second[0]) - first[0];
    const long double spanY = Wide(second[1]) - first[1];
    const long double spanZ = Wide(second[2]) - first[2];
    const float lengthSquared =
        static_cast<float>((spanZ * spanZ + spanY * spanY) + spanX * spanX);

    // 0x0044DC04, and 0x0044DC0D throws the answer away.
    static_cast<void>(::nfs::Named<RootFn>(&::nfs::math::SquareRootRaw)(lengthSquared));

    place[0] = middleX;
    place[1] = middleY;
    place[2] = middleZ;

    ::nfs::Named<DropFn>(&::nfs::sweep13::Destructor_76e220)(probe);
    return true;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0044da10, nfs::math::ChooseArrestLocation);
NFS_DIAGNOSTIC_CODE(0x0044da10, nfs::math::ChooseArrestLocation);
