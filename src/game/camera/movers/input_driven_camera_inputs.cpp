#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/interface_index_storage.h"
#include "game/camera/movers/input_driven_camera_mover.h"
#include "game/math/curves/parameter_graph.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/message/queues/actionqueue.h"
#include "core/hook.h"
#include "game/camera/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::net { bool NFS_STDCALL WCollisionMgr_GetWorldHeightAtPoint(const float*,float*,float*); }
namespace nfs::camera {
namespace {
template<class T> T& At(void* p,unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+offset);
}
template<class T> const T& At(const void* p,unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(p)+offset);
}
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
float Constant(unsigned address) { return *reinterpret_cast<const float*>(address); }
void* Object(unsigned address) { return reinterpret_cast<void*>(address); }
long double Wide(float value) { return value; }
using DirectorFn=void*(NFS_THISCALL*)(void*);
using CameraFn=void*(NFS_THISCALL*)(void*);
using PlaceFn=void(NFS_THISCALL*)(void*,const float*);
using ProbeFn=bool NFS_STDCALL(const float*,float*,float*);
unsigned NegatedInput(unsigned value) {
    unsigned axis;
    // Native negating switch arms round their shared slot before dispatch.
    asm volatile("flds %1\n\tfmuls " NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "\n\tfstps %0"
        : "=m"(axis) : "m"(value) : "memory","st");
    return axis;
}
}  // namespace
void InputDrivenCameraMover::PlaceCameraOnGround() {
    auto* const self=this;
    const void* const record = At<const void*>(self, 0x1c);

    // 0x0047E6B1..0x0047E6CF. The order is the disassembly's, not a guess: the
    // first word is +0x44 turned round, the second +0x48, the third +0x40.
    float point[3];
    unsigned active;
    asm volatile("flds 0x48(%[record])\n\t"
                 "flds 0x40(%[record])\n\t"
                 "flds 0x44(%[record])\n\t"
                 "movl %[gate],%[active]\n\t"
                 "fchs\n\tfstps (%[point])\n\t"
                 "fxch %%st(1)\n\tfstps 4(%[point])\n\t"
                 "fstps 8(%[point])"
        : [active] "=&r"(active),"=m"(point)
        : [record] "r"(record),[point] "r"(point),
          [gate] "m"(Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)))
        : "memory","st","st(1)","st(2)");
    if(active==0) return;

    void* const holder = At<void*>(Global<void*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset)), 0x0);
    if (holder == nullptr) {
        return;
    }

    void* const director = At<DirectorFn>(At<void*>(holder, 0x0), 0x4)(holder);
    if (director == nullptr) {
        return;
    }

    // 0x0047E707. The height comes back into the point's own second word.
    ::nfs::Named<ProbeFn>(&::nfs::net::WCollisionMgr_GetWorldHeightAtPoint)(&point[0], &point[1], nullptr);
    asm volatile("flds %0\n\tfadds %1\n\tfstps %0"
        : "+m"(point[1])
        : "m"(Global<float>(NFS_AT_INT(rdata_008945E6,
            __builtin_offsetof(::nfs::copy::Rdata_008945E6,field_06))))
        : "memory","st");

    void* const camera =
        At<CameraFn>(At<void*>(director, 0x0), 0x54)(director);
    At<PlaceFn>(At<void*>(camera, 0x0), 0x5c)(camera, &point[0]);
}

void InputDrivenCameraMover::DispatchInput(unsigned identifier,unsigned valueBits) {
    const float value=__builtin_bit_cast(float,valueBits);
    unsigned axisBits=valueBits;
        switch (identifier) {
            case 0x35:  // 0x0047E566
                liftInput = Wide(value) * Constant(NFS_AT_INT(sharedCameraAndMathFloat10));
                break;
            case 0x36:  // 0x0047E57B
                liftInput = Wide(value) * Constant(NFS_AT_INT(sharedFloatNegative10));
                break;

            case 0x37:  // 0x0047E590, then into 0x38
            case 0x3b:
                axisBits = NegatedInput(valueBits);
                [[fallthrough]];
            case 0x38:  // 0x0047E59E
            case 0x3c:
                quarterInput = Wide(__builtin_bit_cast(float,axisBits)) * Constant(NFS_AT_INT(sharedFloatNegative20));
                break;

            case 0x3a:  // 0x0047E5B3, then into 0x39
                axisBits = NegatedInput(valueBits);
                [[fallthrough]];
            case 0x39:  // 0x0047E5C1
                axisInput = Wide(__builtin_bit_cast(float,axisBits)) * Constant(NFS_AT_INT(sharedFloat20));
                break;

            case 0x3e:  // 0x0047E5D6, then into 0x3D
                axisBits = NegatedInput(valueBits);
                [[fallthrough]];
            case 0x3d:  // 0x0047E5E4
                planarInput = Wide(__builtin_bit_cast(float,axisBits)) * Constant(NFS_AT_INT(earlySharedFloatNegativeOne)) *
                                        Constant(NFS_AT_INT(sharedFloat20));
                break;

            case 0x40:  // 0x0047E5FF, then into 0x3F
            case 0x44:
                axisBits = NegatedInput(valueBits);
                [[fallthrough]];
            case 0x3f:  // 0x0047E60D
            case 0x43:
                elevationRate = static_cast<short>(::nfs::math::IntegerConversion::ToInt32(
                    Wide(__builtin_bit_cast(float,axisBits)) * Constant(NFS_AT_INT(earlySharedFloatNegativeOne)) *
                    Constant(NFS_AT_INT(rdata_00895080))));
                break;

            case 0x41:  // 0x0047E62E, then into 0x42
            case 0x45:
                axisBits = NegatedInput(valueBits);
                [[fallthrough]];
            case 0x42:  // 0x0047E63C
            case 0x46:
                headingRate = static_cast<short>(::nfs::math::IntegerConversion::ToInt32(
                    Wide(__builtin_bit_cast(float,axisBits)) * Constant(NFS_AT_INT(rdata_0089507C))));
                break;

            // 0x0047E657 and 0x0047E684. Mask 0x44 leaves only the exact zero
            // on its own side, so anything else -- a NaN included -- sets one.
            case 0x47:
                PrimaryCameraSpeedModifier() =
                    value != Constant(NFS_AT_INT(sharedFloatZero)) ? 1 : 0;
                break;
            case 0x48:
                SecondaryCameraSpeedModifier() =
                    value != Constant(NFS_AT_INT(sharedFloatZero)) ? 1 : 0;
                break;

            case 0x49:  // 0x0047E6AE
                PlaceCameraOnGround();
                break;

            default:  // 0x0047E559 sends everything outside 0x35..0x49 here
                break;
        }

}
void InputDrivenCameraMover::ApplyInputs() {
    message::ActionQueue* const first=inputs;
    if(first==nullptr || first->IsEmpty()) return;
    do {
        const volatile message::ActionQueue::Slot* const entry=inputs->GetAction();
        // Native key is captured before Curve; identifier is read afterwards.
        const unsigned key=entry!=nullptr?entry->valueBits:0u;
        float value;
        math::GraphArguments graphInput{&value, key};
        reinterpret_cast<const math::ParameterGraph*>(NFS_AT(data_008EE2A0))
            ->Evaluate(graphInput);
        unsigned valueBits;
        asm volatile("movl %1,%0" : "=r"(valueBits) : "m"(value) : "memory");
        const unsigned identifier=entry!=nullptr?entry->kind:0u;
        DispatchInput(identifier,valueBits);
        inputs->Advance();
    } while(!inputs->IsEmpty());
}
void NFS_THISCALL ApplyInputDrivenCameraInputs(void* self) {
    static_cast<InputDrivenCameraMover*>(self)->ApplyInputs();
}
}  // namespace nfs::camera
NFS_BIND_CODE(0x0047e4d0,nfs::camera::ApplyInputDrivenCameraInputs);
NFS_DIAGNOSTIC_CODE(0x0047e4d0,nfs::camera::ApplyInputDrivenCameraInputs);
