#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/net/sessions/online_manager_storage.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
long double TableAngleScrubbed(float first, float second);
void TurnRowsAboutSecondAxis(const void* source, float turns, void* result);
}  // namespace nfs::math
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



// 0x00740C90, 688 bytes, thiscall, `ret 0x4` -- `this` in ecx (`mov edi,ecx`
// at 0x00740C9E) and one stack word, the holder the three interfaces are
// looked up in. One caller, 0x0075E210.
//
// The body pushes a stored camera state out to whatever is listening: a view
// (0x004040E0), a lens (0x00403F90) and a mode (0x00404010), each fetched out
// of the holder's map at +0x4 by 0x005D59F0. Only the first of them is
// mandatory: the other two are simply skipped when the map has no entry
// (0x00740CCA, 0x00740F16).
//
// The fourth argument slot -- the holder, already in ebp -- is reused as a
// local byte, which `ret 0x4` snaps off with the argument. It is cleared at
// 0x00740CAF and read at 0x00740CEE, and nothing ever sets it, so the value
// that reaches the test at 0x00740CF9 is nought unless one of the four
// shortcuts at 0x00740CEA put a one in al on the way. Those four are: the
// stage interface missing, its slot 0x38 answering 2, the second interface
// (0x00404040) missing, or its slot 0x4C answering nought. The straight path
// is therefore taken only when the object's own byte at +0x70 is set AND one
// of those four held; anything else goes the long way.
//
// Straight path (0x00740CFD): the object's own three vectors go out as they
// stand -- position at +0x00 through slot 0x5C, the quaternion at +0x30
// through slot 0x74, the vector at +0x10 through slot 0x60, and the vector at
// +0x40 through slot 0x64.
//
// Long path (0x00740D23): the same two vectors are copied into the frame
// first (0x00740D27..0x00740D4E) and then corrected.
//
//  * When the stage interface exists, the height above the stage's own point
//    (slot 0x20) is measured. `fcom` against 0x00894B68 (-10.0) with mask
//    0x41 and `jne` at 0x00740D6A keeps only "greater"; `fcomp` against
//    0x00890BF8 (10.0) with mask 0x5 and `jp` at 0x00740D77 keeps only
//    "less". Inside that band both copied vectors take their height from the
//    stage instead (slots 0x20 and 0x24).
//  * The position is only handed over at all when it has moved far enough in
//    both x and z: `|copy.x - stage.x| > [0x009B1C24]` at 0x00740DC0 and
//    `|copy.z - stage.z| > [0x009B1EBC]` at 0x00740DEA, both mask 0x41 with
//    `jne`, so both keep only "greater". The absolute value is the original's
//    own -- `fcom` 0.0, mask 0x5, `jp` past the `fchs` -- which negates only
//    on a strictly negative value and leaves a NaN alone, exactly as the
//    ternary below does. Both globals live in .data, so both are read afresh.
//  * The second vector always goes out (0x00740E04).
//  * The orientation is turned to match. The stored quaternion becomes a
//    four-by-four (0x00740E10) and its heading is read off as
//    angle(m[0x28], -m[0x20]) (0x00740E2F); the view's own matrix (slot 0x40)
//    is read into the same block and its heading read the same way
//    (0x00740E5B); the view matrix is then turned about its second axis by
//    the difference (0x00740E77) and handed back through slot 0x70.
//  * The vector that goes out through slot 0x64 is built from the stage's
//    third point (slot 0x28) for x and z and the object's own +0x44 for y
//    (0x00740E8B..0x00740EAD).
//
// The lens interface takes four words off the object -- +0x0C, +0x1C, +0x2C
// and +0x60 -- and the byte at +0x71 widened to a word. The four go out as
// the words the original moves them as (`mov`, not through the coprocessor at
// any of the four sites), so they are carried here as words too: what they
// mean is not decided by anything in this body.
//
// One stated difference. The original writes the first heading into its
// frame (`fstp` at 0x00740E34) and so rounds it, and takes the second
// straight off the coprocessor stack, wide. Our 0x005CB5D0 is declared to
// answer `float`, so both are rounded here. Matching the declaration of the
// body that stands at the address is the rule; the width of that answer
// belongs to that body, not to this call.
//
// The mode interface takes the byte at +0x72, and takes it unless that byte
// is 2 or more and the mode's slot 0x4 already answers 2 or more
// (0x00740F18..0x00740F28).

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline void** VtableOf(void* self) { return *reinterpret_cast<void***>(self); }

inline long double Wide(float value) { return value; }

// The original's absolute value: `fcom` against nought, mask 0x5, `jp` over
// the `fchs`. Only "less" has odd parity there, so only a strictly negative
// value is negated and a NaN comes back untouched. It is taken and given
// back wide because the original never puts the difference into memory
// between the subtraction and the comparison.
inline long double Absolute(long double value) {
    return value < Constant(NFS_AT_INT(sharedFloatZero)) ? -value : value;
}

// The interfaces are reached through a real vtable -- `mov eax,[esi]` and
// then `call [eax+N]` with the object in ecx -- so every one of these is
// thiscall with the object first.
using AskFn = int NFS_THISCALL(void*);
using PointFn = const float* NFS_THISCALL(void*);
using TakeVectorFn = void NFS_THISCALL(void*, const float*);
using TakeMatrixFn = void NFS_THISCALL(void*, const void*);
using FillMatrixFn = void NFS_THISCALL(void*, void*);
using TakeWordFn = void NFS_THISCALL(void*, unsigned);
using MakeViewFn = void* NFS_THISCALL(void*);

// 0x005D59F0 -- the holder's sorted map, keyed by a word. Ours:
// nfs::stl::SortedFindValue8, hence CodeAt. thiscall, `ret 0x4`.
using FindFn = void* NFS_THISCALL(void*, unsigned);


// 0x005CB5D0 -- the angle of a pair, in fractions of a turn, with tiny and
// unordered inputs scrubbed to nought first. Ours:
// nfs::math::TableAngleScrubbed, hence CodeAt. cdecl, bare `ret`.
using AngleFn = long double(float, float);

// 0x005C6BB0 -- rows turned about the second axis. Ours:
// nfs::math::TurnRowsAboutSecondAxis, hence CodeAt. cdecl, bare `ret`. The
// original hands it one block as both source and destination, which the body
// allows: it takes each row into a local before it writes the row back.
using TurnFn = void(const void*, float, void*);

}  // namespace

void NFS_THISCALL PublishViewState_740c90(void* self, void* holder) {
    void* const map = At<void*>(holder, 0x4);

    // 0x00740CA2: the view the state goes to.
    void* const view =
        reinterpret_cast<MakeViewFn*>(VtableOf(holder)[0x54 / 4])(holder);

    // 0x00740CAF: cleared and never set, so the long path is what a body
    // that gets past all four shortcuts takes.
    bool shortcut = false;

    void* const stage = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(map,
        CodeAddress(0x004040e0u));
    if (stage == nullptr) {
        shortcut = true;  // 0x00740CC0
    } else if (reinterpret_cast<AskFn*>(VtableOf(stage)[0x38 / 4])(stage) ==
               2) {
        shortcut = true;  // 0x00740CCC
    } else {
        void* const other =
            ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(map, CodeAddress(0x00404040u));
        if (other == nullptr) {
            shortcut = true;  // 0x00740CDD
        } else if (reinterpret_cast<AskFn*>(VtableOf(other)[0x4c / 4])(other) ==
                   0) {
            shortcut = true;  // 0x00740CE8
        }
    }

    const float* placed = nullptr;
    float aimed[3] = {0.0f, 0.0f, 0.0f};

    if (At<unsigned char>(self, 0x70) != 0 && shortcut) {
        // 0x00740CFD.
        reinterpret_cast<TakeVectorFn*>(VtableOf(view)[0x5c / 4])(
            view, &At<float>(self, 0x00));
        reinterpret_cast<TakeMatrixFn*>(VtableOf(view)[0x74 / 4])(
            view, &At<float>(self, 0x30));
        reinterpret_cast<TakeVectorFn*>(VtableOf(view)[0x60 / 4])(
            view, &At<float>(self, 0x10));
        placed = &At<float>(self, 0x40);
    } else {
        // 0x00740D27: both vectors are copied before anything moves them.
        float position[3] = {At<float>(self, 0x00), At<float>(self, 0x04),
                             At<float>(self, 0x08)};
        float second[3] = {At<float>(self, 0x10), At<float>(self, 0x14),
                           At<float>(self, 0x18)};

        if (stage != nullptr) {
            // 0x00740D54.
            const float* const point =
                reinterpret_cast<PointFn*>(VtableOf(stage)[0x20 / 4])(stage);
            const long double above = Wide(position[1]) - point[1];
            if (above > Constant(NFS_AT_INT(sharedFloatNegative10)) && above < Constant(NFS_AT_INT(earlySharedFloatTen))) {
                position[1] =
                    reinterpret_cast<PointFn*>(VtableOf(stage)[0x20 / 4])(
                        stage)[1];
                second[1] =
                    reinterpret_cast<PointFn*>(VtableOf(stage)[0x24 / 4])(
                        stage)[1];
            }
        }

        // 0x00740D9C: the position only goes out when it has moved far
        // enough in both axes.
        {
            const float* const point =
                reinterpret_cast<PointFn*>(VtableOf(view)[0x20 / 4])(view);
            if (Absolute(Wide(position[0]) - point[0]) >
                Constant(NFS_AT_INT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[192].field_00[1])))) {
                const float* const again =
                    reinterpret_cast<PointFn*>(VtableOf(view)[0x20 / 4])(view);
                if (Absolute(Wide(position[2]) - again[2]) >
                    Constant(NFS_AT_INT(onlineManagerStorage, __builtin_offsetof(::nfs::copy::Bss_009B0FA0, field_80[233].field_0C)))) {
                    reinterpret_cast<TakeVectorFn*>(VtableOf(view)[0x5c / 4])(
                        view, position);
                }
            }
        }

        // 0x00740E04.
        reinterpret_cast<TakeVectorFn*>(VtableOf(view)[0x60 / 4])(view, second);

        // 0x00740E10: the stored orientation, and the heading in it.
        alignas(4) unsigned char basis[0x40];
        ::nfs::math::QuaternionToAffine(&At<float>(self, 0x30), basis);
        const float wanted = ::nfs::Named<AngleFn>(&::nfs::math::TableAngleScrubbed)(
            At<float>(basis, 0x28), -At<float>(basis, 0x20));

        // 0x00740E44: the view's own orientation, and its heading.
        reinterpret_cast<FillMatrixFn*>(VtableOf(view)[0x40 / 4])(view, basis);
        const long double standing = ::nfs::Named<AngleFn>(&::nfs::math::TableAngleScrubbed)(
            At<float>(basis, 0x28), -At<float>(basis, 0x20));

        // 0x00740E77: the view's orientation turned by the difference and
        // handed back.
        ::nfs::Named<TurnFn>(&::nfs::math::TurnRowsAboutSecondAxis)(basis, wanted - standing, basis);
        reinterpret_cast<TakeMatrixFn*>(VtableOf(view)[0x70 / 4])(view, basis);

        // 0x00740E8B: x and z from the view's third point, y from the object.
        aimed[0] =
            reinterpret_cast<PointFn*>(VtableOf(view)[0x28 / 4])(view)[0];
        aimed[1] = At<float>(self, 0x44);
        aimed[2] =
            reinterpret_cast<PointFn*>(VtableOf(view)[0x28 / 4])(view)[2];
        placed = aimed;
    }

    // 0x00740EB1.
    reinterpret_cast<TakeVectorFn*>(VtableOf(view)[0x64 / 4])(view, placed);

    // 0x00740EB9: the lens, if the holder has one.
    void* const lens = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(map,
        CodeAddress(0x00403f90u));
    if (lens != nullptr) {
        reinterpret_cast<TakeWordFn*>(VtableOf(lens)[0x14 / 4])(
            lens, At<unsigned>(self, 0x0c));
        reinterpret_cast<TakeWordFn*>(VtableOf(lens)[0x18 / 4])(
            lens, At<unsigned>(self, 0x1c));
        reinterpret_cast<TakeWordFn*>(VtableOf(lens)[0x1c / 4])(
            lens, At<unsigned>(self, 0x2c));
        reinterpret_cast<TakeWordFn*>(VtableOf(lens)[0x24 / 4])(
            lens, At<unsigned>(self, 0x60));
        reinterpret_cast<TakeWordFn*>(VtableOf(lens)[0x20 / 4])(
            lens, At<unsigned char>(self, 0x71));
    }

    // 0x00740F05: the mode, if the holder has one.
    void* const mode = ::nfs::Named<FindFn>(&::nfs::stl::SortedFindValue8)(map,
        CodeAddress(0x00404010u));
    if (mode != nullptr) {
        bool tell = true;
        if (At<unsigned char>(self, 0x72) >= 2) {
            if (reinterpret_cast<AskFn*>(VtableOf(mode)[0x4 / 4])(mode) >= 2) {
                tell = false;
            }
        }
        if (tell) {
            reinterpret_cast<TakeWordFn*>(VtableOf(mode)[0xc / 4])(
                mode, At<unsigned char>(self, 0x72));
        }
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00740c90, nfs::math::PublishViewState_740c90);
NFS_DIAGNOSTIC_CODE(0x00740c90, nfs::math::PublishViewState_740c90);
