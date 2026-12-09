#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/race/status/race_publication.h"
#include "game/world/roads/wroadnav.h"
#include "game/world/roads/road_network_publication.h"
#include "game/world/roads/trackpathmanager.h"
#include "core/field.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/car/legacy/resetcar.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
bool SegmentsCrossXY(const void* firstStart, const void* firstEnd, const void* secondStart, const void* secondEnd);
void Negate3(float* v);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::sweep13 {
void NFS_THISCALL Destructor_76e220(void* self);
void* NFS_THISCALL Constructor_77b9e0(void* self);
}  // namespace nfs::sweep13
namespace nfs::world {
void NFS_THISCALL SnapToSelectableLane_77ba80(void* self);
}  // namespace nfs::world



// 0x006A46F0, 709 bytes, thiscall, `ret 0x4` -- `this` in ecx (0x006A4711,
// `mov ecx,[ecx+0x34]` before anything else) and one stack word at [ebp+0x8].
// The answer is a byte: `mov al,0x1` at 0x006A4964 on the one path that
// finishes and `xor al,al` at 0x006A49A5 and 0x006A4966's neighbour otherwise.
// Its only caller is 0x006B08C0.
//
// It drops the probe object on a point, and if every test passes it publishes
// the probe's own position and heading back into the point it was handed.
//
// The subsystem is not proved. Three of what it calls are nfs::math
// (0x00722980, 0x0040FE20, 0x00401B50), three sit in unknown/ (0x0077B9E0 and
// 0x0076E220 as nfs::sweep13, 0x007862D0 as WRoadNav), one is the stl
// concentrator and one -- 0x00789870 -- is still the game's. Neither share
// reaches the 0.7 a verdict needs, and the caller carries no name, so the body
// stays in unknown/.
//
// The SEH frame -- `push 0xFFFFFFFF; push 0x0087C9CB; fs:0`, unregistered at
// 0x006A496D and 0x006A49A7 -- is not reproduced, and neither are its level
// slots at 0x006A4742, 0x006A4954 and 0x006A498C. The module is built
// -fno-exceptions.
//
// Two things the original writes are dead and are not written out. The pair
// `mov [esp+0x1c],ebx` / `mov [esp+0x20],0x3` at 0x006A48A6 lands two words
// below the out slot 0x00789870 fills, and nothing reads them again -- they
// belong to a constructor MSVC inlined, whose object address it computed into
// ecx at 0x006A48A2 and then never passed: 0x00789870 takes its three words off
// the stack (`ret 0xc`) and writes ecx before it reads it. The other is
// `mov edi,edi` at 0x006A465E, padding.
//
// The clamp at 0x006A47F4 is read by mask, not by shape. `test ah,0x41` with
// `jne` at 0x006A47EE leaves only "greater" behind, so an unordered delta goes
// to 0x006A497D and is compared against the low bound. `test ah,0x5` with `jp`
// at 0x006A4803 keeps the probe's own delta wherever the high bound is not
// strictly below it -- unordered included. And `test ah,0x44` with `jp` at
// 0x006A4816 continues on equality alone. Written in C++ the three come out as
// they stand here: `!(delta > low)`, `high < delta` and `delta == bound` each
// send NaN down the same arm the mask does.
//
// The height gate at 0x006A48C6 is the absolute value idiom: `test ah,0x5`
// with `jp` skips the `fchs` for anything that is not strictly negative, and
// the `fcomp` after it continues only while the magnitude is strictly below
// the bound at 0x008AAE84.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

unsigned char* Byte(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

long double Wide(float value) { return value; }

unsigned BitsOf(float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

float AsFloat(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

// 0x0077B9E0 and 0x0076E220, ours (world/destructor.cpp): the probe's
// constructor and destructor. The object is 0x2E8 bytes -- the frame reserves
// from entry-0x2F8 up to the SEH slot at entry-0x4.
using MakeFn = void* NFS_THISCALL(void* self);
using DropFn = void NFS_THISCALL(void* self);

// 0x0077BA80: thiscall, bare `ret`, nothing on the stack. Still the game's.
using SettleFn = void NFS_THISCALL(void* self);

// 0x005D59F0, ours as nfs::stl::SortedFindValue8: thiscall, one stack word.
using FindValueFn = void* NFS_THISCALL(void* self, unsigned key);

// 0x00722980, ours as nfs::math::SegmentsCrossXY: cdecl, four points of two
// words each.
using CrossFn = bool(const void* firstStart, const void* firstEnd,
                     const void* secondStart, const void* secondEnd);

// 0x00789870: `ret 0xc` with all three words read off the stack -- stdcall,
// not thiscall. It fills one word through the second argument at 0x0078993D
// and guards the third against null at 0x00789937, which is why passing
// nothing there is safe.


// 0x0040FE20, ours as nfs::math::NormaliseIntoGated: cdecl, source then
// destination.
using NormaliseFn = float*(const float* source, float* destination);

// 0x00401B50, ours as nfs::math::Negate3: cdecl, in place.
using NegateFn = void(float* vector);

// The scale pushed as a word at the lookup, one over the probe's own.
const unsigned kUnitScale = 0x3f800000u;

// The kind the record is looked up under. It is the address of a function,
// used the way the original uses it -- as a number that names a kind.
const unsigned kKindKey = CodeAddress(0x00403700u);

}  // namespace

bool NFS_THISCALL ResetCar_FindNearestRoad(void* self, void* point) {
    auto* const reset = static_cast<::nfs::car::ResetCar*>(self);
    void* const owner = At<void*>(reset->field_34, 0x4);
    if (::nfs::Named<FindValueFn>(&::nfs::stl::SortedFindValue8)(owner, kKindKey) == nullptr) {
        // 0x006A499C. The probe has not been built yet, so this arm leaves
        // without tearing it down.
        return false;
    }

    alignas(8) unsigned char probe[0x2e8];
    ::nfs::Named<MakeFn>(&::nfs::sweep13::Constructor_77b9e0)(probe);

    At<int>(probe, 0x78) = 2;
    At<int>(probe, 0x80) = 5;

    // 0x006A473B. All three have to hold; the original writes the one before
    // it tests the last of them and falls through to the zero otherwise.
    void* const session = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    const bool gated = session != nullptr &&
                       At<unsigned char>(session, 0x198a) != 0 &&
                       NFS_OBJ(bss_009B3829, .field_00) != 0;
    At<unsigned char>(probe, 0x51) = gated ? 1u : 0u;

    unsigned heading[3];
    heading[0] = At<unsigned>(point, 0x10);
    heading[1] = At<unsigned>(point, 0x14);
    heading[2] = At<unsigned>(point, 0x18);

    At<unsigned char>(probe, 0x54) = 1u;

    ::nfs::world::WRoadNav::InitializeAtPoint(
        reinterpret_cast<::nfs::world::WRoadNav*>(probe), reinterpret_cast<unsigned>(point),
        reinterpret_cast<unsigned>(heading), 0u, kUnitScale);
    ::nfs::Named<SettleFn>(&::nfs::world::SnapToSelectableLane_77ba80)(probe);

    if (At<unsigned char>(probe, 0x50) == 0) {
        ::nfs::Named<DropFn>(&::nfs::sweep13::Destructor_76e220)(probe);
        return false;
    }

    // 0x006A47D9. The difference stays wide through both comparisons -- the
    // original never stores it.
    const long double delta = Wide(At<float>(probe, 0x9c)) - At<float>(point, 0x4);
    const float low = Global<const float>(NFS_AT(sharedFloatNegative6));
    const float high = Global<const float>(NFS_AT(sharedCarAndMathFloat6));

    long double bound;
    if (!(delta > low)) {
        bound = low;
    } else if (high < delta) {
        bound = high;
    } else {
        bound = delta;
    }

    if (!(delta == bound)) {
        ::nfs::Named<DropFn>(&::nfs::sweep13::Destructor_76e220)(probe);
        return false;
    }

    // 0x006A481C. Two flat points, each the third component followed by the
    // negated first.
    unsigned probeFlat[2];
    unsigned pointFlat[2];
    probeFlat[0] = At<unsigned>(probe, 0xa0);
    probeFlat[1] = BitsOf(-At<float>(probe, 0x98));
    pointFlat[0] = At<unsigned>(point, 0x8);
    pointFlat[1] = BitsOf(-At<float>(point, 0x0));

    const auto& paths = ::nfs::world::TrackPathManager::Get();
    const int count = paths.barrierCount;
    if (count > 0) {
        unsigned step = 0u;
        int index = 0;
        do {
            // 0x006A4853. The base is read again on every turn; the count is
            // not -- the original keeps it in a slot at 0x006A484B.
            unsigned char* const entry =
                static_cast<unsigned char* const volatile&>(paths.barrierRecords) + step;
            if (At<unsigned char>(entry, 0x10) != 0 &&
                ::nfs::Named<CrossFn>(&::nfs::math::SegmentsCrossXY)(entry, entry + 8, pointFlat,
                                                    probeFlat)) {
                ::nfs::Named<DropFn>(&::nfs::sweep13::Destructor_76e220)(probe);
                return false;
            }
            ++index;
            step += 0x18u;
        } while (index < count);
    }

    unsigned reading;
    if (::nfs::world::WCollisionMgr::HeightAtPoint(
        reinterpret_cast<const float*>(Byte(probe, 0x98)), reinterpret_cast<float*>(&reading), nullptr) == 0) {
        ::nfs::Named<DropFn>(&::nfs::sweep13::Destructor_76e220)(probe);
        return false;
    }

    long double lift = Wide(At<float>(point, 0x4)) - AsFloat(reading);
    if (lift < 0) {
        lift = -lift;
    }
    if (!(lift < Global<const float>(NFS_AT(rdata_008AAE84)))) {
        ::nfs::Named<DropFn>(&::nfs::sweep13::Destructor_76e220)(probe);
        return false;
    }

    ::nfs::StoreWord(point, 0x0, At<unsigned>(probe, 0x98));
    ::nfs::StoreWord(point, 0x4, At<unsigned>(probe, 0x9c));
    ::nfs::StoreWord(point, 0x8, At<unsigned>(probe, 0xa0));

    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseIntoGated)(
        reinterpret_cast<const float*>(Byte(probe, 0xbc)),
        reinterpret_cast<float*>(Byte(point, 0x10)));

    // 0x006A4911. The row is `slot * 0x16` past the table, and the original
    // tests the sum itself for zero rather than the table.
    const int slot = At<short>(probe, 0x8e);
    const unsigned row = ::nfs::world::PublishedRoadNetwork().segments +
                         static_cast<unsigned>(slot * 0x16);
    if (row != 0) {
        const unsigned flags =
            At<unsigned short>(reinterpret_cast<void*>(row), 0xa);
        if (((flags >> 15) & 1u) != 0) {
            const unsigned char wanted = At<unsigned char>(probe, 0x8c);
            const unsigned char standing =
                static_cast<unsigned char>((flags >> 2) & 1u);
            if (wanted != standing) {
                ::nfs::Named<NegateFn>(&::nfs::math::Negate3)(
                    reinterpret_cast<float*>(Byte(point, 0x10)));
            }
        }
    }

    ::nfs::Named<DropFn>(&::nfs::sweep13::Destructor_76e220)(probe);
    return true;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006a46f0, nfs::math::ResetCar_FindNearestRoad);
NFS_DIAGNOSTIC_CODE(0x006a46f0, nfs::math::ResetCar_FindNearestRoad);
