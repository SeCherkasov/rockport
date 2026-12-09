#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/camera/original_data/action_resource_names.h"
#include "game/math/transforms/transform.h"
#include "game/math/vectors/vector_constant_operands.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/registered_interface.h"
#include "game/car/physics/physicsobject.h"
#include "game/car/vehicles/pvehicle.h"
#include "game/world/legacy/wworldpos.h"
#include "game/sim/service_factory_registry.h"
#include "core/field.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::ai {
void TrackFor_4237a0(void* vehicle);
}  // namespace nfs::ai
namespace nfs::frontend {
void NFS_THISCALL Hermes_Message_Deliver(void* self);
}  // namespace nfs::frontend
namespace nfs::math {
void* MakePoint_4011c0(void* out, const void* v, unsigned w);
}  // namespace nfs::math
namespace nfs::message {
unsigned* MJumpCut__GetKind(unsigned* out);
}  // namespace nfs::message
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl



namespace nfs::car {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    typedef T Alias __attribute__((may_alias));
    return *reinterpret_cast<Alias*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

inline unsigned LoadWord685810(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

// Every `fstp DWORD` of the original is a rounding to float.
inline float Narrow685810(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

inline long double Wide685810(float value) {
    return static_cast<long double>(value);
}

}  // namespace

// Slots read through the vehicle (this-0x80), the camera it answers from
// slot 0x54, and the objects at this+0x40, this+0x44, this+0x58 and this.
// Arity from the caller's side: every push before the call is gone after it
// (the next frame access at a known offset proves the depth).
using Pointer685810Fn = void* NFS_THISCALL(void* self);
using Value685810Fn = unsigned NFS_THISCALL(void* self);
using Fill685810Fn = void NFS_THISCALL(void* self, void* out);
using Vector685810Fn = void NFS_THISCALL(void* self, const void* vector);
using Real685810Fn = long double NFS_THISCALL(void* self);
using Corner685810Fn = const unsigned* NFS_THISCALL(void* self,
                                                    unsigned index);
using CornerSpan685810Fn = long double NFS_THISCALL(void* self,
                                                    unsigned index,
                                                    unsigned scaleBits);
using CornerReal685810Fn = long double NFS_THISCALL(void* self,
                                                    unsigned index);
using Place685810Fn = void NFS_THISCALL(void* self, void* matrix,
                                        const void* position);
using Plain685810Fn = void NFS_THISCALL(void* self);
using Ready685810Fn = unsigned char NFS_THISCALL(void* self);
using Notify685810Fn = void NFS_THISCALL(void* self, int flag);

// 0x0046A5B0 -- cdecl, bare `ret`; writes the kind to `out`.
using Kind685810Fn = unsigned* (unsigned* out);
// 0x005CC240 -- cdecl, bare `ret`.
using Hash685810Fn = unsigned(const char* text);
// 0x0065FAF0 -- thiscall, no stack words, bare `ret`.
using Deliver685810Fn = void NFS_THISCALL(void* message);
// 0x00789870 -- stdcall, `ret 0xC`, a byte answer; the ecx the original
// loads (a manager {0, 3} at +0x24) is not read by it.

// 0x00449320 -- thiscall, one word, `ret 4`.
using Position685810Fn = ::nfs::world::Construct_449320Fn;
// 0x004011C0 -- cdecl, three words, bare `ret`; answers `out`.
using Point685810Fn = void* (void* out, const void* v, unsigned w);
// 0x00466520 -- cdecl, three words, bare `ret`.
using Rotate685810Fn = void(const void* point, const void* matrix,
                            void* result);
// 0x00789190 -- thiscall, two words, `ret 8`.
using Face685810Fn = unsigned NFS_THISCALL(void* self, const void* point,
                                           int flag);
// 0x00768200 -- thiscall, one word, `ret 4`; answers on the register stack.
using Surface685810Fn = long double NFS_THISCALL(void* self,
                                                 const void* point);
// 0x0040FEB0 -- cdecl, two words, bare `ret`.
using Unit685810Fn = void(const void* source, void* destination);
// 0x0041EA60 -- cdecl, three words, bare `ret`.
using Cross685810Fn = void* (const void* first, const void* second,
                             void* out);
// 0x005D59F0 -- thiscall, one word, `ret 4`.
using Find685810Fn = void* NFS_THISCALL(void* self, unsigned key);
// 0x004237A0 -- cdecl, one word, bare `ret`.
using Track685810Fn = void(void* vehicle);


// Per-placement storage has semantic lifetimes, not original ESP offsets.
// Only provider payloads retain their required byte representation. The matrix
// staging area is also the four corners, as in the original operation.
struct PVehicle::GroundPlacement {
    void* port;
    void* vehicle;
    void* camera;
    const unsigned* position;
    const void* forward;
    unsigned char groundFound;
    unsigned phaseWord;
    float placedPosition[3];
    float acrossSpan[3];
    float crossSpan[3];
    unsigned zeroCornerW;
    float groundOrigin[4];
    float cornerMean[4];
    float spanMidpoint[3];
    float groundHeight;
    float crossMidpoint[3];
    float cornerScale;
    union { float matrix[16]; float corners[4][4]; } geometry;
    float cameraOffset[3];
    unsigned cameraNotice[5];
    float basis[16];
    float projectedMean[4];
    // Existing calls use this WWorldPos scratch prefix, not a full-size claim.
    alignas(4) unsigned char groundCursor[0x3c];
    unsigned placementEvent[18];
};

void PVehicle::NotifyGroundPlacement(GroundPlacement& state) {
    // 0x00685851..0x006858AA: a message {kind, port hash, 0x14, 0, value}
    // delivered at +0xDC.
    const unsigned value = Slot<Value685810Fn>(state.vehicle, 0x70)(state.vehicle);
    ::nfs::Named<Kind685810Fn>(&::nfs::message::MJumpCut__GetKind)(&At<unsigned>(&state.phaseWord, 0x0));
    ::nfs::StoreWord(state.cameraNotice, 0x0, LoadWord685810(&state.phaseWord, 0x0));
    ::nfs::StoreWord(state.cameraNotice, 0x4, 0u);
    ::nfs::StoreWord(state.cameraNotice, 0x8, 0x14u);
    ::nfs::StoreWord(state.cameraNotice, 0xc, 0u);
    ::nfs::StoreWord(state.cameraNotice, 0x10, value);
    ::nfs::StoreWord(state.cameraNotice, 0x4,
                     ::nfs::Named<Hash685810Fn>(&::nfs::HashString)(
                         reinterpret_cast<const char*>(::nfs::camera::action_resources::kMessagePortName.Address())));
    ::nfs::Named<Deliver685810Fn>(&::nfs::frontend::Hermes_Message_Deliver)(state.cameraNotice);
}

void PVehicle::PrepareGroundPlacement(GroundPlacement& state) {
    // 0x006858AF..0x00685929: the camera fills +0xD0; the probe point is
    // the position lifted by its +0xD4; the orientation from `forward`.
    Slot<Fill685810Fn>(state.camera, 0x48)(state.camera, state.cameraOffset);
    ::nfs::StoreWord(state.placedPosition, 0x0, state.position[0]);
    ::nfs::StoreWord(state.placedPosition, 0x4, state.position[1]);
    At<float>(state.placedPosition, 0x4) = Narrow685810(Wide685810(At<float>(state.placedPosition, 0x4)) +
                                      Wide685810(At<float>(state.cameraOffset, 0x4)));
    ::nfs::StoreWord(state.placedPosition, 0x8, state.position[2]);
    void* const built = ::nfs::math::Matrix4::BuildDirectionFrame(
        state.geometry.matrix, state.forward, nullptr);
    ::nfs::CopyWords(state.basis, built, 0x10);

    Slot<Vector685810Fn>(state.camera, 0x60)(state.camera,
                                       &::nfs::math::ZeroVectorOperand<0>());
    Slot<Vector685810Fn>(state.camera, 0x64)(state.camera,
                                       &::nfs::math::ZeroVectorOperand<0>());
}

void PVehicle::ProbeGroundPlacement(GroundPlacement& state) {
    // 0x0068592C..0x0068597F: the probe.
    void* const gauge = At<void*>(state.port, 0x40);
    state.groundFound = 1;
    At<float>(&state.phaseWord, 0x0) =
        Narrow685810(Slot<Real685810Fn>(gauge, 0x94)(gauge));
    At<float>(&state.cornerScale, 0x0) = Narrow685810(
        Slot<Real685810Fn>(state.camera, 0x18)(state.camera) *
        Wide685810(At<float>(&state.phaseWord, 0x0)));
    const unsigned char hit = ::nfs::world::WCollisionMgr::HeightAtPoint(
        reinterpret_cast<const float*>(state.placedPosition), reinterpret_cast<float*>(&state.groundHeight), nullptr);

    void* const corners = At<void*>(state.port, 0x44);
    if (hit == 0) {
        // 0x00685981..0x006859A1.
        ::nfs::StoreWord(state.placedPosition, 0x0, state.position[0]);
        ::nfs::StoreWord(state.placedPosition, 0x4, state.position[1]);
        ::nfs::StoreWord(state.placedPosition, 0x8, state.position[2]);
        state.groundFound = 0;
    } else if (corners == nullptr) {
        // 0x006859AB..0x006859D5: the ground height lifted by +0xD4.
        ::nfs::StoreWord(state.placedPosition, 0x0, state.position[0]);
        At<float>(state.placedPosition, 0x4) = Narrow685810(Wide685810(At<float>(&state.groundHeight, 0x0)) +
                                          Wide685810(At<float>(state.cameraOffset, 0x4)));
        ::nfs::StoreWord(state.placedPosition, 0x8, state.position[2]);
    } else {
        FitGroundPlacement(state, corners);
    }

}

void PVehicle::FitGroundPlacement(GroundPlacement& state, void* corners) {
        // 0x006859DA..0x00685A68: a ground cursor at +0x140, the found
        // point {x, height, z, 1} at +0x130 and its copy at +0x44, the
        // sum of the corners at +0x58 (from the zero vector 0x008A2FC0).
        ::nfs::Named<Position685810Fn>(&::nfs::world::Construct_449320)(state.groundCursor,
                                                      0x3ccccccdu);
        ::nfs::StoreWord(state.groundCursor, 0x34, LoadWord685810(state.cameraOffset, 0x4));
        ::nfs::StoreWord(state.placedPosition, 0x4, LoadWord685810(&state.groundHeight, 0x0));
        ::nfs::StoreWord(state.cornerMean, 0x0, ::nfs::math::vectorConstants.zeroWords[0]);
        ::nfs::StoreWord(state.cornerMean, 0x4, ::nfs::math::vectorConstants.zeroWords[1]);
        ::nfs::StoreWord(state.cornerMean, 0x8, ::nfs::math::vectorConstants.zeroWords[2]);
        ::nfs::StoreWord(state.cornerMean, 0xc, ::nfs::math::vectorConstants.zeroWords[3]);
        void* const found = ::nfs::Named<Point685810Fn>(&::nfs::math::MakePoint_4011c0)(
            state.projectedMean, state.placedPosition, 0x3f800000u);
        const unsigned found0 = LoadWord685810(found, 0x0);
        const unsigned found1 = LoadWord685810(found, 0x4);
        const unsigned found2 = LoadWord685810(found, 0x8);
        const unsigned found3 = LoadWord685810(found, 0xc);
        ::nfs::StoreWord(state.groundOrigin, 0x0, found0);
        ::nfs::StoreWord(state.groundOrigin, 0x4, found1);
        ::nfs::StoreWord(state.groundOrigin, 0x8, found2);
        ::nfs::StoreWord(state.groundOrigin, 0xc, found3);
        ::nfs::StoreWord(&state.zeroCornerW, 0x0, 0u);

        // 0x00685A70..0x00685B9F: four corners into +0x90, +0xA0, +0xB0,
        // +0xC0.
        const float quarter = NFS_OBJ(sharedFloatQuarter);
        for (unsigned index = 0; index < 4; ++index) {
            ::nfs::StoreWord(&state.phaseWord, 0x0, index);
            const unsigned* const source =
                Slot<Corner685810Fn>(corners, 0x10)(corners, index);
            const unsigned s0 = source[0];
            const unsigned s1 = source[1];
            const unsigned s2 = source[2];
            unsigned char* const corner = reinterpret_cast<unsigned char*>(state.geometry.corners[index]);
            ::nfs::StoreWord(corner, 0x0, s0);
            ::nfs::StoreWord(corner, 0x4, s1);
            ::nfs::StoreWord(corner, 0x8, s2);
            ::nfs::StoreWord(corner, 0xc, LoadWord685810(&state.zeroCornerW, 0x0));

            At<float>(state.cornerMean, 0x0) = Narrow685810(
                Wide685810(At<float>(corner, 0x0)) * quarter +
                Wide685810(At<float>(state.cornerMean, 0x0)));
            ::nfs::StoreWord(corner, 0x4, 0u);
            At<float>(state.cornerMean, 0x8) = Narrow685810(
                Wide685810(At<float>(corner, 0x8)) * quarter +
                Wide685810(At<float>(state.cornerMean, 0x8)));
            At<float>(state.cornerMean, 0xc) = Narrow685810(
                Wide685810(At<float>(corner, 0xc)) * quarter +
                Wide685810(At<float>(state.cornerMean, 0xc)));

            ::nfs::CodeAt<Rotate685810Fn>(0x00466520u)(corner, state.basis,
                                                       corner);
            for (unsigned part = 0; part < 4; ++part) {
                At<float>(corner, part * 4) = Narrow685810(
                    Wide685810((state.groundOrigin)[part]) +
                    Wide685810(At<float>(corner, part * 4)));
            }

            ::nfs::CodeAt<Face685810Fn>(0x00789190u)(state.groundCursor, corner, 1);
            if ((At<unsigned char>(state.groundCursor, 0x30) & 1u) == 0) {
                state.groundFound = 0;
                continue;
            }
            // 0x00685B40..0x00685B86: the corner's height is the ground
            // under it plus what the object says of its span.
            At<float>(state.acrossSpan, 0x0) =
                Narrow685810(Slot<CornerSpan685810Fn>(corners, 0x2c)(
                    corners, index, LoadWord685810(&state.cornerScale, 0x0)));
            At<float>(state.acrossSpan, 0x0) = Narrow685810(
                Slot<CornerReal685810Fn>(corners, 0x64)(corners, index) -
                Wide685810(At<float>(state.acrossSpan, 0x0)));
            At<float>(corner, 0x4) = Narrow685810(
                ::nfs::CodeAt<Surface685810Fn>(0x00768200u)(state.groundCursor,
                                                            corner) +
                Wide685810(At<float>(state.acrossSpan, 0x0)) +
                Wide685810(At<float>(state.cameraOffset, 0x4)));
        }

        if (state.groundFound == 0) {
            // 0x00685BAD..0x00685BC8.
            ::nfs::StoreWord(state.placedPosition, 0x0, state.position[0]);
            ::nfs::StoreWord(state.placedPosition, 0x4, state.position[1]);
            ::nfs::StoreWord(state.placedPosition, 0x8, state.position[2]);
        } else {
            // 0x00685BCD..0x00685CFA: midpoints of the corner pairs,
            // each rounded: (0,1) at +0x68, (2,3) at +0x24, (0,2) at
            // +0x34, (1,3) at +0x7C.
            const float half = NFS_OBJ(sharedGeneralHalf);
            auto mid = [&](const float* a, const float* b) {
                return Narrow685810(
                    (Wide685810(*a) +
                     Wide685810(*b)) *
                    half);
            };
            const float* const c0 = state.geometry.corners[0];
            const float* const c1 = state.geometry.corners[1];
            const float* const c2 = state.geometry.corners[2];
            const float* const c3 = state.geometry.corners[3];
            At<float>(state.spanMidpoint, 0x0) = mid(c1, c0);
            At<float>(state.spanMidpoint, 0x4) = mid(c1 + 1, c0 + 1);
            At<float>(state.spanMidpoint, 0x8) = mid(c1 + 2, c0 + 2);
            At<float>(state.acrossSpan, 0x0) = mid(c2, c3);
            At<float>(state.acrossSpan, 0x4) = mid(c3 + 1, c2 + 1);
            At<float>(state.acrossSpan, 0x8) = mid(c3 + 2, c2 + 2);
            At<float>(state.crossSpan, 0x0) = mid(c2, c0);
            At<float>(state.crossSpan, 0x4) = mid(c2 + 1, c0 + 1);
            At<float>(state.crossSpan, 0x8) = mid(c2 + 2, c0 + 2);
            At<float>(state.crossMidpoint, 0x0) = mid(c3, c1);
            At<float>(state.crossMidpoint, 0x4) = mid(c3 + 1, c1 + 1);
            At<float>(state.crossMidpoint, 0x8) = mid(c3 + 2, c1 + 2);

            // 0x00685D01..0x00685DCB: rows 2 and 0 of the matrix at +0xF0
            // from the two spans, row 1 and row 0 again as normalised
            // crosses, and the corner sum turned by it into +0x130.
            for (unsigned part = 0; part < 3; ++part) {
                (state.basis + 8)[part] = Narrow685810(
                    Wide685810((state.spanMidpoint)[part]) -
                    Wide685810((state.acrossSpan)[part]));
            }
            ::nfs::CodeAt<Unit685810Fn>(0x0040feb0u)(state.basis + 8, state.basis + 8);
            for (unsigned part = 0; part < 3; ++part) {
                (state.basis)[part] = Narrow685810(
                    Wide685810((state.crossMidpoint)[part]) -
                    Wide685810((state.crossSpan)[part]));
            }
            ::nfs::CodeAt<Unit685810Fn>(0x0040feb0u)(state.basis, state.basis);
            ::nfs::CodeAt<Cross685810Fn>(0x0041ea60u)(state.basis + 8, state.basis,
                                                      state.basis + 4);
            ::nfs::CodeAt<Cross685810Fn>(0x0041ea60u)(state.basis + 4, state.basis + 8,
                                                      state.basis);
            ::nfs::CodeAt<Rotate685810Fn>(0x00466520u)(state.cornerMean, state.basis,
                                                       state.projectedMean);

            // 0x00685DD0..0x00685EA1: the centre of the four midpoints,
            // less the turned sum, into +0x18. Which partial sums the
            // original rounds (+0x60, +0x6C, +0x70, +0x44) and which it
            // keeps on the register stack is followed exactly.
            const long double spanX =
                (Wide685810(At<float>(state.acrossSpan, 0x0)) +
                 Wide685810(At<float>(state.spanMidpoint, 0x0))) *
                half;
            const long double spanY =
                (Wide685810(At<float>(state.acrossSpan, 0x4)) +
                 Wide685810(At<float>(state.spanMidpoint, 0x4))) *
                half;
            At<float>(state.cornerMean, 0x8) = Narrow685810(
                (Wide685810(At<float>(state.acrossSpan, 0x8)) +
                 Wide685810(At<float>(state.spanMidpoint, 0x8))) *
                half);
            const long double crossX =
                (Wide685810(At<float>(state.crossMidpoint, 0x0)) +
                 Wide685810(At<float>(state.crossSpan, 0x0))) *
                half;
            At<float>(state.spanMidpoint, 0x4) = Narrow685810(
                (Wide685810(At<float>(state.crossMidpoint, 0x4)) +
                 Wide685810(At<float>(state.crossSpan, 0x4))) *
                half);
            At<float>(state.spanMidpoint, 0x8) = Narrow685810(
                (Wide685810(At<float>(state.crossMidpoint, 0x8)) +
                 Wide685810(At<float>(state.crossSpan, 0x8))) *
                half);
            At<float>(state.groundOrigin, 0x0) = Narrow685810((crossX + spanX) * half);
            const long double centreY =
                (Wide685810(At<float>(state.spanMidpoint, 0x4)) + spanY) * half;
            const long double centreZ =
                (Wide685810(At<float>(state.spanMidpoint, 0x8)) +
                 Wide685810(At<float>(state.cornerMean, 0x8))) *
                half;
            At<float>(state.groundOrigin, 0x0) = Narrow685810(
                Wide685810(At<float>(state.groundOrigin, 0x0)) -
                Wide685810(At<float>(state.projectedMean, 0x0)));
            ::nfs::StoreWord(state.placedPosition, 0x0, LoadWord685810(state.groundOrigin, 0x0));
            At<float>(state.groundOrigin, 0x4) = Narrow685810(
                centreY - Wide685810(At<float>(state.projectedMean, 0x4)));
            At<float>(state.groundOrigin, 0x8) = Narrow685810(
                centreZ - Wide685810(At<float>(state.projectedMean, 0x8)));
            ::nfs::StoreWord(state.placedPosition, 0x4, LoadWord685810(state.groundOrigin, 0x4));
            ::nfs::StoreWord(state.placedPosition, 0x8, LoadWord685810(state.groundOrigin, 0x8));
        }

}

void PVehicle::CommitGroundPlacement(GroundPlacement& state) {
    // 0x00685EA5..0x00685F1A: the camera places the vehicle; the matrix
    // with the position as its last row goes to +0x90.
    Slot<Place685810Fn>(state.camera, 0x98)(state.camera, state.basis, state.placedPosition);
    const unsigned x = LoadWord685810(state.placedPosition, 0x0);
    const unsigned y = LoadWord685810(state.placedPosition, 0x4);
    ::nfs::CopyWords(state.geometry.matrix, state.basis, 0x10);
    const unsigned z = LoadWord685810(state.placedPosition, 0x8);
    ::nfs::StoreWord(state.geometry.matrix, 0x30, x);
    ::nfs::StoreWord(state.geometry.matrix, 0x34, y);
    ::nfs::StoreWord(state.geometry.matrix, 0x38, z);
    ::nfs::StoreWord(state.geometry.matrix, 0x3c, 0x3f800000u);

    // 0x00685F1A..0x00685F64: an event {0x008A6738, matrix, value} at
    // +0x17C fired under the key 0x998C21C0.
    const unsigned owner = Slot<Value685810Fn>(state.vehicle, 0x70)(state.vehicle);
    ::nfs::StoreWord(state.placementEvent, 0x0, NFS_AT(rdata_008A6738));
    ::nfs::CopyWords(reinterpret_cast<unsigned char*>(state.placementEvent) + 0x4, state.geometry.matrix, 0x10);
    ::nfs::StoreWord(state.placementEvent, 0x44, owner);
    ::nfs::sim::ServiceFactoryRegistry::Fire(0x998c21c0u, state.placementEvent);
}

unsigned char PVehicle::FinishGroundPlacement(GroundPlacement& state) {
    // 0x00685F69..0x00685F8D.
    void* const listed = Slot<Pointer685810Fn>(state.vehicle, 0x20)(state.vehicle);
    if (listed != nullptr) {
        void* const entry = ::nfs::Named<Find685810Fn>(&::nfs::stl::SortedFindValue8)(
            At<void*>(listed, 0x4),
                sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::OnlinePlayer>());
        if (entry != nullptr) {
            Slot<Plain685810Fn>(entry, 0xc)(entry);
        }
    }

    // 0x00685F90..0x00685FA0.
    void* const judge = At<void*>(state.port, 0x58);
    if (judge != nullptr) {
        const unsigned char ready = Slot<Ready685810Fn>(judge, 0xc)(judge);
        if (ready == 0) {
            state.groundFound = ready;
        }
    }

    // 0x00685FA4..0x00685FFC: four behaviours reset on the physics object,
    // the key read out of each global into +0x24.
    auto* const physics = reinterpret_cast<PhysicsObject*>(
        reinterpret_cast<unsigned>(state.port) - 0xacu);
    ::nfs::StoreWord(state.acrossSpan, 0x0, NFS_OBJ(bss_0092C658));
    physics->ResetBehavior(reinterpret_cast<const unsigned*>(state.acrossSpan));
    ::nfs::StoreWord(state.acrossSpan, 0x0, NFS_OBJ(bss_0092C5A0));
    physics->ResetBehavior(reinterpret_cast<const unsigned*>(state.acrossSpan));
    ::nfs::StoreWord(state.acrossSpan, 0x0, NFS_OBJ(bss_0092C5F0));
    physics->ResetBehavior(reinterpret_cast<const unsigned*>(state.acrossSpan));
    ::nfs::StoreWord(state.acrossSpan, 0x0, NFS_OBJ(bss_00926190));
    physics->ResetBehavior(reinterpret_cast<const unsigned*>(state.acrossSpan));

    // 0x00686001..0x0068602E.
    Slot<Notify685810Fn>(state.port, 0x94)(state.port, 0);
    const unsigned char placed = state.groundFound;
    At<unsigned char>(state.port, 0xdc) = placed == 0 ? 1 : 0;
    ::nfs::Named<Track685810Fn>(&::nfs::ai::TrackFor_4237a0)(
        reinterpret_cast<unsigned>(state.port) - 0xacu != 0 ? state.vehicle : nullptr);
    return state.groundFound;
}

unsigned char PVehicle::PlaceOnGround(void* port, const unsigned* position,
                                    const void* forward) {
    const unsigned portAddress = reinterpret_cast<unsigned>(port);
    void* const vehicle = reinterpret_cast<void*>(portAddress - 0x80u);
    void* const camera = Slot<Pointer685810Fn>(vehicle, 0x54)(vehicle);
    if (camera == nullptr || At<void*>(port, 0x40) == nullptr)
        return 0;
    GroundPlacement state;
    state.port = port;
    state.vehicle = vehicle;
    state.camera = camera;
    state.position = position;
    state.forward = forward;
    NotifyGroundPlacement(state);
    PrepareGroundPlacement(state);
    ProbeGroundPlacement(state);
    CommitGroundPlacement(state);
    return FinishGroundPlacement(state);
}

namespace {
// Original receiver is the placement port. Keep its accepted two-word thiscall
// boundary; the owner operation explicitly retains this raw interface pointer.
unsigned char NFS_THISCALL PlaceVehicleOnGround(void* port,
                                               const unsigned* position,
                                               const void* forward) {
    return PVehicle::PlaceOnGround(port, position, forward);
}
} // namespace
} // namespace nfs::car

NFS_BIND_CODE(0x00685810, nfs::car::PlaceVehicleOnGround);
NFS_DIAGNOSTIC_CODE(0x00685810, nfs::car::PlaceVehicleOnGround);
