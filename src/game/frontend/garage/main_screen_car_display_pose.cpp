#include "core/original_data/shared/shared_float_operands.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/array/element_lifetime.h"
#include "game/car/render/car_part_grid.h"
#include "game/frontend/legacy/frontendrenderingcar.h"
#include "game/math/scalar/integer_conversion.h"
// 0x007A96C0 -- rebuild the transforms of a car rig's four corners and
// publish them into the two banks the renderer reads. Thiscall with one word
// on the stack: `ret 0x4` at 0x007A9D44 and 0x007A9D53, and ecx is read at
// 0x007A96EC before anything writes it. The only caller is 0x007B9EA0, which
// hands over its own +0x34 as that word.
//
// The rig is the object the car-record code calls the rig: the attribute
// owner at +0x0318 that 0x00737AD0 and 0x00737B60 read, the published
// heading at +0x0320, the body transform at +0x0330, and the two banks of
// four matrices at +0x0370 and +0x0470. Two flags at +0x0580 and +0x0584 are
// cleared on the way, and +0x0574 is cleared on the refusal path only.
//
// Three things stop the body before it starts, and all three take the same
// exit: the rig's own address plus eight is zero (the original compares the
// address of the field, not the field), that field holds -1, or the caller's
// +0x6C is set. That path writes +0x0574 and nothing else.
//
// What the body computes:
//
//   * four corner rows, one per corner, through 0x00737AD0 into a sixteen
//     byte slot each -- a corner the rig cannot answer for becomes
//     {0, 0, 0, 1.0} -- plus one lift value per corner through 0x00737B60,
//     defaulting to 1.5;
//   * two running sums, one over the lift values and one over the third
//     word of each corner row; the difference of the two, each quartered and
//     then shortened by 0.025, is the third component of a probe vector
//     whose first two come from 0x009B9E50 and 0x009B9E54;
//   * a heading matrix: identity turned about Z by an angle the display mode
//     chooses, which the probe is then carried through (0x006BD940 is the
//     import at 0x008904B8 and writes *four* floats, which is why the probe
//     is four words wide) and the first three components of the answer go to
//     +0x0320;
//   * a body matrix: identity turned about Z, then X, then Y, by three more
//     mode-chosen angles, copied to +0x0330;
//   * two banks of four matrices, each an identity turned about Z by the
//     angle for 21.6723 degrees -- but only the first two of the four, the
//     original's `cmp esi,0x40` with `jg` over the pair of calls -- and each
//     given its own corner row as the last row. The two banks come out
//     identical; the original builds them separately all the same.
//
// The mode is [0x0091CAE0]+0x18, read afresh before each of the four angles,
// and every angle is `(int)(degrees * 65536.0f) / 360` -- the sixteen-bit
// unit the sine table at 0x0045DB30 takes. The four chains differ:
//
//   0x007A98AB  2 -> 302.853, 3 or 5 -> 0, otherwise 134.413
//   0x007A99C1  5 -> 340, otherwise 304.97
//   0x007A9A19  5 -> -0.379623, otherwise 0
//   0x007A9A71  5 -> -0.000193, otherwise 0
//
// Every slot here that the original fills with an integer immediate and then
// reads with `fld` is kept as a word and converted through memcpy: the corner
// rows, the lift values, the probe and all eighteen matrices are written by
// `mov` on our side exactly where they are written by `mov` on the
// original's, so nothing crosses the register stack that did not cross it
// there.
//
// The tail reports the finished probe to 0x004AF820, which is `ret 0x10` and
// nothing else. The original still loads ecx for it, so the call is written
// thiscall with four words even though the target reads neither. The native
// callback only pops the same sixteen bytes. Three tests guard it: the
// stage behind 0x00911FA8 has a +0x58, the caller's +0x2C has its byte at
// +0x621 set, and that same +0x2C plus 0x310 is not zero.

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/main_screen.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void* eMulVector3(void* result, const void* matrix, const void* vector);;
using eMulVector3Fn = void*(void* result, const void* matrix, const void* vector);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math



namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

unsigned char* PtrAt(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

float Value(unsigned bits) {
    float value;
    __builtin_memcpy(&value, &bits, sizeof value);
    return value;
}

unsigned Bits(float value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

// 0x00404DB0 -- walk `count` objects `stride` apart and call the thiscall
// method on each; stdcall, `ret 0x10`. The method here is 0x00402310, which
// answers its own object and does nothing else.

// 0x00516E10 answers the object at 0x0091CAE0; 0x00516E20 answers its +0x18.
using OwnerFn = void*();
using ModeFn = int NFS_THISCALL(void*);

// 0x006BDD20, 0x006BDBB0 and 0x006BDC60 -- out = left turned about Z, X and
// Y by a sixteen-bit angle. All three are cdecl with three words.
using TurnFn = void* (void*, const void*, int);

// 0x006BD940 -- the import at 0x008904B8 with its operands reordered. It
// fills four floats, not three.
using CarryFn = void* (void*, const void*, const void*);

// 0x00444FE0 -- copy a 4x4 matrix, cdecl with two words.
using CopyMatrixFn = void(void*, const void*);

// 0x004AF820 -- `ret 0x10`.
using NoticeFn = void NFS_THISCALL(void*, void*, void*, unsigned, unsigned);


int Mode() {
    return ::nfs::CodeAt<ModeFn>(0x00516e20u)(::nfs::CodeAt<OwnerFn>(0x00516e10u)());
}

// Degrees to the sixteen-bit unit, the way the original spells it: multiply
// by the cell at 0x00893348, truncate, then divide the integer by 360.
int ToAngle(long double degrees) {
    return ::nfs::math::IntegerConversion::ToInt32(degrees * ::nfs::math::FixedPoint16Scale()) / 360;
}

// The sixteen immediates MSVC writes out one at a time. The barrier is there
// because a plain run of stores at -O3 becomes a `memset` the original never
// calls.
void LoadIdentity(unsigned* matrix) {
    unsigned* const cells = ::nfs::Opaque(matrix);
    cells[0] = 0x3f800000u;
    cells[1] = 0u;
    cells[2] = 0u;
    cells[3] = 0u;
    cells[4] = 0u;
    cells[5] = 0x3f800000u;
    cells[6] = 0u;
    cells[7] = 0u;
    cells[8] = 0u;
    cells[9] = 0u;
    cells[10] = 0x3f800000u;
    cells[11] = 0u;
    cells[12] = 0u;
    cells[13] = 0u;
    cells[14] = 0u;
    cells[15] = 0x3f800000u;
}


// Scratch belongs to the whole native update, including the final notification.
// These are local buffers, not a physical layout or ownership declaration.
struct CarDisplayPoseUpdate {
    GarageMainScreen* self;
    FrontEndRenderingCar* rig;
    alignas(16) unsigned corners[4][4];
    unsigned lift[4];
    alignas(16) unsigned probe[4];
    alignas(16) unsigned heading[16];
    alignas(16) unsigned pose[16];
    alignas(16) unsigned firstBank[4][16];
    alignas(16) unsigned secondBank[4][16];
    unsigned zeroed[3];

    void GatherCornersAndProbe() {
        if (NFS_OBJ(bss_009B09DC) != 0u) {
            NFS_OBJ(bss_009B09DC) = 0u;
        }

        ::nfs::array::ForEachStridedElement(corners, 0x10, 4,
            ::nfs::array::LeaveElementUninitialized);

        float dropped = 0.0f;
        float raised = 0.0f;
        for (int corner = 0; corner < 4; ++corner) {
            if (!::nfs::car::CopyCarPartPosition(
                    reinterpret_cast<::nfs::car::CarPartRows*>(rig), corner, reinterpret_cast<float*>(corners[corner]))) {
                corners[corner][0] = 0u;
                corners[corner][1] = 0u;
                corners[corner][2] = 0u;
                corners[corner][3] = 0x3f800000u;
            }
            if (!::nfs::car::CopyCarPartExtent(
                    reinterpret_cast<::nfs::car::CarPartRows*>(rig), corner, reinterpret_cast<float*>(&lift[corner]))) {
                lift[corner] = 0x3fc00000u;
            }
            volatile float dropSlot = static_cast<float>(
                static_cast<long double>(dropped) + Value(lift[corner]));
            dropped = dropSlot;
            corners[corner][3] = 0x3f800000u;
            volatile float raiseSlot = static_cast<float>(
                static_cast<long double>(raised) + Value(corners[corner][2]));
            raised = raiseSlot;
        }

        At<unsigned>(rig, 0x580) = 0u;
        At<unsigned>(rig, 0x584) = 0u;

        probe[0] = NFS_OBJ(bss_009B9E50);
        probe[1] = NFS_OBJ(bss_009B9E54);
        volatile float reachSlot = static_cast<float>(
            static_cast<long double>(dropped) * NFS_OBJ(sharedFloatQuarter) -
            static_cast<long double>(raised) * NFS_OBJ(sharedFloatQuarter) -
            NFS_OBJ(sharedFloat0p025));
        const float reach = reachSlot;
        probe[2] = Bits(reach);

    }

    void BuildPlacement() {
        LoadIdentity(heading);

        int mode = Mode();
        long double turn;
        if (mode == 2) {
            turn = NFS_OBJ(rdata_008B719C, .field_00);
        } else if (mode == 3 || mode == 5) {
            turn = NFS_OBJ(sharedFloatZero);
        } else {
            turn = NFS_OBJ(rdata_008B7180, .field_00);
        }
        ::nfs::CodeAt<TurnFn>(0x006bdd20u)(heading, heading, ToAngle(turn));

        ::nfs::Named<::nfs::math::eMulVector3Fn>(&::nfs::math::eMulVector3)(probe, heading, probe);
        At<unsigned>(rig, 0x320) = probe[0];
        At<unsigned>(rig, 0x324) = probe[1];
        At<unsigned>(rig, 0x328) = probe[2];

        LoadIdentity(pose);

        mode = Mode();
        turn = (mode == 5) ? NFS_OBJ(rdata_008B71E0, .field_00)
                           : NFS_OBJ(rdata_008B71A8, .field_00);
        ::nfs::CodeAt<TurnFn>(0x006bdd20u)(pose, pose, ToAngle(turn));

        mode = Mode();
        turn = (mode == 5) ? NFS_OBJ(rdata_008B71D8)
                           : NFS_OBJ(sharedFloatZero);
        ::nfs::CodeAt<TurnFn>(0x006bdbb0u)(pose, pose, ToAngle(turn));

        mode = Mode();
        turn = (mode == 5) ? NFS_OBJ(rdata_008B71DC)
                           : NFS_OBJ(sharedFloatZero);
        ::nfs::CodeAt<TurnFn>(0x006bdc60u)(pose, pose, ToAngle(turn));

        ::nfs::Named<CopyMatrixFn>(&::nfs::math::CopyMatrix4x4_444fe0)(PtrAt(rig, 0x330u), pose);

    }

    void BuildWheelBanks() {
        const int spin = ToAngle(NFS_OBJ(data_00905E20));

        for (int corner = 0; corner < 4; ++corner) {
            LoadIdentity(firstBank[corner]);
            LoadIdentity(secondBank[corner]);
            if (corner <= 1) {
                ::nfs::CodeAt<TurnFn>(0x006bdd20u)(secondBank[corner],
                                            secondBank[corner], spin);
                ::nfs::CodeAt<TurnFn>(0x006bdd20u)(firstBank[corner], firstBank[corner],
                                            spin);
            }
            firstBank[corner][12] = corners[corner][0];
            firstBank[corner][13] = corners[corner][1];
            firstBank[corner][14] = corners[corner][2];
            firstBank[corner][15] = corners[corner][3];
            secondBank[corner][12] = corners[corner][0];
            secondBank[corner][13] = corners[corner][1];
            secondBank[corner][14] = corners[corner][2];
            secondBank[corner][15] = corners[corner][3];
        }

        unsigned char* target = PtrAt(rig, 0x370u);
        const unsigned* source = firstBank[0];
        for (int left = 4; left != 0; --left) {
            ::nfs::Named<CopyMatrixFn>(&::nfs::math::CopyMatrix4x4_444fe0)(target, source);
            target += 0x40;
            source += 16;
        }

        target = PtrAt(rig, 0x470u);
        source = secondBank[0];
        for (int left = 4; left != 0; --left) {
            ::nfs::Named<CopyMatrixFn>(&::nfs::math::CopyMatrix4x4_444fe0)(target, source);
            target += 0x40;
            source += 16;
        }

    }

    void NotifyPlacement() {
        void* const stage = NFS_OBJ(bss_00911FA8, .field_00);
        if (At<void*>(stage, 0x58) == nullptr) {
            return;
        }
        void* const owner = At<void*>(self, 0x2c);
        if (At<unsigned char>(owner, 0x621) == 0u) {
            return;
        }
        if (reinterpret_cast<unsigned>(owner) + 0x310u == 0u) {
            return;
        }

        zeroed[0] = 0u;
        zeroed[1] = 0u;
        zeroed[2] = 0u;
        ::nfs::CodeAt<NoticeFn>(0x004af820u)(At<void*>(stage, 0x58), probe, zeroed,
                                      reinterpret_cast<unsigned>(NFS_OBJ(bss_00919650, .field_40)),
                                      At<unsigned>(self, 0x70));
    }
};

}  // namespace

__attribute__((force_align_arg_pointer))
void NFS_THISCALL UpdateCarDisplayPoseReference(
    GarageMainScreen* self, FrontEndRenderingCar* rig) {
    auto* const obj = static_cast<::nfs::frontend::GarageMainScreen*>(self);
    if (reinterpret_cast<unsigned>(rig) + 8u == 0u ||
        At<int>(rig, 0x8) == -1 || obj->unk_6c != 0u) {
        At<unsigned>(rig, 0x574) = 0u;
        return;
    }

    CarDisplayPoseUpdate update;
    update.self = self;
    update.rig = rig;
    update.GatherCornersAndProbe();
    update.BuildPlacement();
    update.BuildWheelBanks();
    update.NotifyPlacement();
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a96c0, nfs::frontend::GarageMainScreen::UpdateCarDisplayPose);
NFS_DIAGNOSTIC_CODE(0x007a96c0, nfs::frontend::GarageMainScreen::UpdateCarDisplayPose);
