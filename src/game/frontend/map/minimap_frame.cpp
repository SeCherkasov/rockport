#if defined(__i386__)
#include "core/original_data/shared/camera_support_tables.h"
#include "game/race/status/race_publication.h"
#include "game/sim/world.h"
#include "game/frontend/legacy/minimap.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl { void* NFS_THISCALL SortedFindValue8(void*, unsigned); }
namespace nfs::frontend {

namespace {
typedef unsigned Word __attribute__((may_alias));
typedef void* Pointer __attribute__((may_alias));
template<class T> volatile T& At(const volatile void* base, unsigned offset) {
    return *reinterpret_cast<volatile T*>(const_cast<unsigned char*>(
        static_cast<const volatile unsigned char*>(base)) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void* const table = At<Pointer>(object, 0);
    return reinterpret_cast<Fn*>(At<Pointer>(table, offset));
}
using Vehicle = void* NFS_THISCALL(void*);
using Speed = long double NFS_THISCALL(void*);
}

struct Minimap::Frame {
    void* player;
    void* moving;
    volatile unsigned* actualSpeed;
    Word heading[2];
    Word position[2];
};

bool Minimap::HasFrameWork() {
    const unsigned enabledLow = At<Word>(this, 0x20);
    const unsigned flagsLow = At<Word>(this, 0x18);
    const unsigned enabledHigh = At<Word>(this, 0x24);
    const unsigned flagsHigh = At<Word>(this, 0x1c);
    return ((enabledLow & flagsLow) | (enabledHigh & flagsHigh)) != 0;
}

void Minimap::ChooseFrameRotation() {
    At<Word>(this, 0xc4) = 1;
    if (::nfs::sim::SimulationWorld::UserMode() == 1) {
        At<Word>(this, 0xc4) = 0;
        return;
    }
    void* const race = Global<void*>(::nfs::race::PublishedRaceStatus::Address());
    const bool inRace = At<Word>(race, 0x1968) != 0;
    void* const optionsOwner = NFS_OBJ(bss_0091CF90, .field_00);
    void* const options = At<Pointer>(optionsOwner, 0x10);
    if (At<unsigned char>(options, inRace ? 0x3c : 0x3d) == 0) {
        At<Word>(this, 0xc4) = 0;
    }
}

void Minimap::ReadFrameMotion(Frame& work) {
    // Native resolves the second vehicle slot before replacing original S4.
    Vehicle* const getVehicle = Slot<Vehicle>(work.player, 4);
    *work.actualSpeed = 0;
    void* const vehicle = getVehicle(work.player);
    ::nfs::frontend::Minimap::ProjectVehicleVectors(reinterpret_cast<float*>(work.position),
                     reinterpret_cast<float*>(work.heading), vehicle);
    void* const interfaces = At<Pointer>(vehicle, 4);
    work.moving = stl::SortedFindValue8(interfaces, CodeAddress(0x004040e0u));
    if (work.moving != nullptr) {
        // Consume the virtual ST0 reply directly: FABS, then its native F32 cell.
        asm volatile("fabs\n\tfstps %0" : "=m"(*work.actualSpeed)
                     : "t"(Slot<Speed>(work.moving, 0x90)(work.moving))
                     : "st", "memory");
    }
}

void Minimap::PublishFrameTransform(Frame& work) {
    // This accepted binary-angle seam takes the heading's DWORDs, not floats.
    using Angle = unsigned short(unsigned, unsigned);
    const unsigned y = work.heading[1];
    const unsigned x = work.heading[0];
    const unsigned angle = CodeAt<Angle>(0x0045ded0u)(y, x);
    work.heading[0] = angle; // The native heading scratch becomes the FILD word.
    void* const map = At<Pointer>(this, 0x98);
    // Preserve current-CW F32 stores and comparison against the still-wide zoom.
    // AH41 and AH05 also retain unordered/equal branches; no C++ NaN policy.
    asm volatile(
        "fildl %c[heading](%[work])\n\t"
        "fmuls %[angleScale]\n\tfstps 0xac(%[self])\n\t"
        "flds %c[position](%[work])\n\tfsubs 0xac(%[map])\n\t"
        "fdivs 0xb4(%[map])\n\tfstps 0xb0(%[self])\n\t"
        "flds 0xb0(%[map])\n\tfsubs %c[positionY](%[work])\n\t"
        "fdivs 0xb4(%[map])\n\tfadds %[one]\n\tfstps 0xb4(%[self])\n\t"
        "flds %[speed]\n\tfcoms %[maximum]\n\tfnstsw %%ax\n\t"
        "testb $0x41, %%ah\n\tjnz 1f\n\tfstp %%st(0)\n\tflds %[maximum]\n\tjmp 3f\n\t"
        "1: fcoms %[zero]\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\tjp 3f\n\t"
        "fstp %%st(0)\n\tflds %[zero]\n\t"
        "3: flds %[one]\n\tfdivs %[maximum]\n\tfmulp %%st, %%st(1)\n\t"
        "fsubrs %[one]\n\tfsts 0xa8(%[self])\n\tfcomps %[one]\n\t"
        "fnstsw %%ax\n\ttestb $5, %%ah\n\tjp 4f\n\t"
        "movl $0x3f800000, 0xa8(%[self])\n\t4:"
        :
        : [self] "r"(this), [map] "r"(map), [work] "r"(&work),
          [heading] "i"(offsetof(Frame, heading)),
          [position] "i"(offsetof(Frame, position)),
          [positionY] "i"(offsetof(Frame, position) + 4),
          [speed] "m"(*work.actualSpeed),
          [angleScale] "m"(*reinterpret_cast<const float*>(NFS_AT(packedAngleDegreesPerUnit))),
          [maximum] "m"(*reinterpret_cast<const float*>(NFS_AT(data_008F3AB0))),
          [zero] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedFloatZero))),
          [one] "m"(*reinterpret_cast<const float*>(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax", "cc", "memory", "st", "st(1)");
}

void Minimap::UpdateFrameArt(Frame& work) {
    UpdateTrackArt();
    if (At<Word>(this, 0xc4) == 0) At<Word>(this, 0xac) = 0;
    UpdateCopElements(work.moving);
    UpdateRacerElements();
    UpdateSecondaryPlayerElement();
    UpdateItemElements();
    UpdateGameplayElements(work.player);
}

void __attribute__((noipa, force_align_arg_pointer))
Minimap::UpdateFrame(volatile unsigned& playerAndSpeed) {
    if (!HasFrameWork()) return;
    void* const player = reinterpret_cast<void*>(playerAndSpeed);
    if (player == nullptr || Slot<Vehicle>(player, 4)(player) == nullptr) return;
    Frame work; // Native two-pair output scratch is not preinitialized.
    work.player = player;
    work.actualSpeed = &playerAndSpeed;
    ChooseFrameRotation();
    void* volatile outgoingPlayer = player;
    PlaceTilesForPlayer(outgoingPlayer);
    ReadFrameMotion(work);
    PublishFrameTransform(work);
    UpdateFrameArt(work);
}

namespace minimap_frame_entries {
void __attribute__((noipa, force_align_arg_pointer)) Body(Minimap* self, volatile unsigned* player) {
    self->UpdateFrame(*player);
}
void NFS_THISCALL __attribute__((naked, noipa)) Update(Minimap*, void*) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c0\n\taddl $8, %%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret $4" : : "i"(&Body) : "memory");
}
}
}  // namespace nfs::frontend
NFS_BIND_CODE(0x0059DB50, nfs::frontend::minimap_frame_entries::Update);
NFS_DIAGNOSTIC_CODE(0x0059DB50, nfs::frontend::minimap_frame_entries::Update);
#else
#include "game/frontend/map/map_numeric.h"
#include "game/math/scalar/tableangle.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cmath>
namespace nfs::frontend {
void MinimapNumeric::UpdateFrame(MinimapPlayer* const volatile& player,
                                 volatile unsigned& speedWord) {
    if (((enabledLow & flagsLow) | (enabledHigh & flagsHigh)) == 0) return;
    MinimapPlayer* const heldPlayer = player;
    if (heldPlayer == nullptr || heldPlayer->Vehicle() == nullptr) return;
    rotate = 1;
    if (environment.userMode == 1) rotate = 0;
    else if ((environment.inRace != 0 ? environment.raceRotates : environment.freeRoamRotates) == 0) rotate = 0;
    MinimapPlayer* volatile outgoingPlayer = heldPlayer;
    PlaceTiles(outgoingPlayer);
    speedWord = 0;
    MinimapVehicle* const vehicle = heldPlayer->Vehicle();
    float position[2], direction[2];
    float* positionCell = position; float* directionCell = direction;
    ProjectVehicleVectors(positionCell, directionCell, *vehicle);
    math::Calculation speed;
    const bool moving = vehicle->Speed(speed);
    if (moving) speedWord = std::bit_cast<unsigned>(math::StoreCalculation32(std::fabs(speed)));
    const unsigned angle = static_cast<unsigned short>(math::TableAngle(direction[1], direction[0]));
    math::WithPrecision([&]<class Real>() {
        heading = math::StoreCalculation32(math::IntegerFloatProduct<Real>(static_cast<int>(angle), 0.0054931640625f));
        MapTrack* const map = track;
        normalizedX = math::StoreCalculation32((Real(position[0]) - map->originX) / map->span);
        normalizedY = math::StoreCalculation32((Real(map->originY) - position[1]) / map->span + Real(1));
        Real heldSpeed = std::bit_cast<float>(unsigned(speedWord));
        if (heldSpeed > environment.maximumSpeed) heldSpeed = environment.maximumSpeed;
        else if (heldSpeed < 0) heldSpeed = 0;
        const Real reciprocal = Real(1) / environment.maximumSpeed;
        const Real fraction = heldSpeed * reciprocal;
        const Real value = Real(1) - fraction;
        zoom = math::StoreCalculation32(value);
        if (value < 1) zoom = 1;
    });
    // Existing element placement is a separate FE/world ownership boundary.
    // The live owner receives the fully published map transform and vehicle.
    services.UpdateTrackArt(*this);
    if (rotate == 0) heading = 0;
    services.UpdateArt(*this, moving ? vehicle : nullptr, heldPlayer);
}
}
#endif
