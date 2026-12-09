#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "game/ai/original_data/objects.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
bool AI_Math_SegmentSphereIntersect(const float*, const float*, const float*, float, float*);
}

namespace nfs::ai {
namespace {
using Body = void* NFS_THISCALL(void*);
using ReadVector = const float* NFS_THISCALL(void*);
using WriteVector = void NFS_THISCALL(void*, const float*);
using SphereEntry = bool(const float*, const float*, const float*, float, float*);
using Normalise = float*(const float*, float*);

template<class Fn> Fn* Slot(void* object, unsigned offset) {
    return *reinterpret_cast<Fn**>(static_cast<unsigned char*>(
        *static_cast<void**>(object)) + offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
float Read(const float& value) { return *static_cast<const volatile float*>(&value); }
float Constant(unsigned address) { return *reinterpret_cast<const volatile float*>(address); }
struct __attribute__((may_alias)) CameraAnchor {
    unsigned char unk_00[0x40];
    volatile float position[3];
    unsigned unk_4c;
    volatile float direction[3];
};
static_assert(offsetof(CameraAnchor, position) == 0x40);
static_assert(offsetof(CameraAnchor, direction) == 0x50);
}

struct AIVehicleHelicopter::CameraAvoidance {
    void* body;
    const float* position;
    const float* velocity;
    float predicted[3], centre[3], crossing[3], outward[3], answered[3];
    volatile float distance, radius, scale;
};

// Original417790 reads the physical result cell only after Normalise returns.
void NFS_THISCALL AIVehicleHelicopter::AvoidCamera(AIVehicleHelicopter*, float*) {
    asm volatile("leal 4(%%esp),%%edx\n\tpushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        :: [run] "i" (&ExecuteCameraAvoidance) : "eax", "ecx", "edx", "memory", "cc");
}

__attribute__((noipa, force_align_arg_pointer))
void AIVehicleHelicopter::ExecuteCameraAvoidance(AIVehicleHelicopter* owner,
                                                const volatile unsigned* resultCell) {
    CameraAvoidance state;
    owner->CaptureCameraAvoidance(state);
    owner->PredictCameraSphere(state);
    if (!owner->FindCameraCrossing(state)) return;
    owner->PublishCameraAvoidance(state, resultCell);
}

void AIVehicleHelicopter::CaptureCameraAvoidance(CameraAvoidance& state) {
    void* const holder = base.base.base.field_34;
    state.body = Slot<Body>(holder, 0x54)(holder);
    state.position = Slot<ReadVector>(state.body, 0x20)(state.body);
    state.velocity = Slot<ReadVector>(state.body, 0x24)(state.body);
}

void AIVehicleHelicopter::PredictCameraSphere(CameraAvoidance& state) {
    auto* const anchor = reinterpret_cast<CameraAnchor*>(NFS_OBJ(bss_00919650, .field_40));
    // The camera basis is permuted: (-Y, Z, X), not the body's axis order.
    const float anchorY = anchor->position[1];
    for (unsigned i = 0; i != 3; ++i) {
        state.predicted[i] = static_cast<long double>(state.velocity[i]) *
            Constant(NFS_AT_INT(aiOneFifth)) + state.position[i];
    }
    const float anchorX = anchor->position[0];
    const float anchorZ = anchor->position[2];
    volatile float negativeY = -static_cast<long double>(anchorY);
    state.centre[0] = -static_cast<long double>(anchor->direction[1]) *
        Constant(NFS_AT_INT(earlySharedFloatFour)) + negativeY;
    state.centre[1] = static_cast<long double>(anchor->direction[2]) *
        Constant(NFS_AT_INT(earlySharedFloatFour)) + anchorZ;
    state.centre[2] = static_cast<long double>(anchor->direction[0]) *
        Constant(NFS_AT_INT(earlySharedFloatFour)) + anchorX;
    const long double x = static_cast<long double>(state.position[0]) - Read(state.centre[0]);
    const long double y = static_cast<long double>(state.position[1]) - Read(state.centre[1]);
    const long double z = static_cast<long double>(state.position[2]) - Read(state.centre[2]);
    volatile float squared = z * z + y * y + x * x;
    state.distance = ::nfs::Named<::nfs::math::SquareRootRawFn>(
        &::nfs::math::SquareRootRaw)(squared);
    state.radius = Constant(NFS_AT_INT(aiPursuitSeven));
    if (state.distance < Constant(NFS_AT_INT(aiPursuitSeven)) &&
        state.distance > Constant(NFS_AT_INT(earlySharedFloatTwo))) {
        state.radius = static_cast<long double>(state.distance) -
            Constant(NFS_AT_INT(earlySharedFloatHalf));
    }
}

bool AIVehicleHelicopter::FindCameraCrossing(CameraAvoidance& state) {
    if (!::nfs::Named<SphereEntry>(&::nfs::math::AI_Math_SegmentSphereIntersect)(
            state.position, state.predicted, state.centre, state.radius, state.crossing)) return false;
    for (unsigned i = 0; i != 3; ++i) {
        state.outward[i] = static_cast<long double>(Read(state.crossing[i])) - Read(state.centre[i]);
    }
    ::nfs::Named<Normalise>(&::nfs::math::NormaliseIntoGated)(state.outward, state.outward);
    return true;
}

void AIVehicleHelicopter::PublishCameraAvoidance(CameraAvoidance& state,
                                               const volatile unsigned* resultCell) {
    float* result = reinterpret_cast<float*>(*resultCell);
    asm volatile("" : "+r"(result) :: "memory");
    const long double depth =
        (static_cast<long double>(Read(state.crossing[2])) - Read(state.predicted[2])) * Read(state.outward[2]) +
        (static_cast<long double>(Read(state.crossing[1])) - Read(state.predicted[1])) * Read(state.outward[1]) +
        (static_cast<long double>(Read(state.crossing[0])) - Read(state.predicted[0])) * Read(state.outward[0]);
    for (unsigned i = 0; i != 3; ++i) {
        volatile float coordinate = static_cast<long double>(Read(state.outward[i])) * depth + Read(state.predicted[i]);
        ::nfs::CopyWords(result + i, const_cast<const float*>(&coordinate), 1);
    }
    // A destination may alias the held velocity buffer. Read it after publication.
    asm volatile("" ::: "memory");
    const long double along = static_cast<long double>(Read(state.outward[0])) * state.velocity[0] +
        static_cast<long double>(Read(state.outward[2])) * state.velocity[2] +
        static_cast<long double>(Read(state.outward[1])) * state.velocity[1];
    state.scale = (static_cast<long double>(Constant(NFS_AT_INT(aiPursuitSeven))) - state.radius) *
        Constant(NFS_AT_INT(earlySharedFloatHalf)) + Constant(NFS_AT_INT(earlySharedFloat1p2));
    const long double amount =
        (along < Constant(NFS_AT_INT(sharedFloatZero)) ? -along : along) * state.scale;
    // Original reloads the body's table before filling the outgoing vector.
    auto* write = Slot<WriteVector>(state.body, 0x60);
    asm volatile("" : "+r"(write) :: "memory");
    for (unsigned i = 0; i != 3; ++i) {
        state.answered[i] = static_cast<long double>(Read(state.outward[i])) * amount + state.velocity[i];
    }
    write(state.body, state.answered);
}
}

NFS_BIND_CODE(0x00417790, nfs::ai::AIVehicleHelicopter::AvoidCamera);
NFS_DIAGNOSTIC_CODE(0x00417790, nfs::ai::AIVehicleHelicopter::AvoidCamera);
