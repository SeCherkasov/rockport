#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/camera/controllers/cubiccameramover.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Native 47CE14/2B/42 uses the scalar sampler at 46F410 (one output word).
namespace nfs::world { void NFS_THISCALL Sample_46f410(void*, float*, float); }

namespace nfs::camera {
namespace {
struct AnchorAngles {
    unsigned char unk_00[0x40];
    float angles[3];
};
static_assert(offsetof(AnchorAngles, angles) == 0x40);
// A raw angle word reaches the established sampler without a caller FP load.
__attribute__((naked, noinline)) void SampleAngle(CubicCameraSampleTable*, float*, const volatile float*) {
    asm volatile("movl 12(%%esp), %%eax\n\tpushl (%%eax)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 12(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\tmovl 12(%%esp), %%ecx\n\t"
        "call %c[sample]\n\t.cfi_adjust_cfa_offset -8\n\tret"
        : : [sample] "i"(&::nfs::world::Sample_46f410) : "memory");
}
void ScaleAngle(volatile float& value) {
    const auto* factor = reinterpret_cast<const volatile float*>(NFS_AT(sharedFloatThirty));
    asm volatile("flds %0\n\tfmuls %1\n\tfstps %0" : "+m"(value) : "m"(*factor) : "memory", "st");
}
}
// Native 47CDD0: held result and a fresh anchor before each sampler call.
void CubicCameraMover::SampleAcceleration(float* result) {
    auto* const fields = static_cast<volatile CubicCameraMover*>(this);
    auto* const first = static_cast<const volatile AnchorAngles*>(fields->field_80);
    CubicCameraSampleTable curve;
    StoreWord(&curve, 0, 5u);
    StoreWord(&curve, 4, 0xc1f00000u);
    StoreWord(&curve, 8, 0x41f00000u);
    StoreWord(&curve, 12, 0x3d888889u);
    StoreWord(&curve, 16, NFS_AT(data_008EDE38, 0x1c));
    SampleAngle(&curve, result, &first->angles[0]);
    auto* const second = static_cast<const volatile AnchorAngles*>(fields->field_80);
    SampleAngle(&curve, result + 1, &second->angles[1]);
    auto* const third = static_cast<const volatile AnchorAngles*>(fields->field_80);
    SampleAngle(&curve, result + 2, &third->angles[2]);
    ScaleAngle(result[0]);
    ScaleAngle(result[1]);
    ScaleAngle(result[2]);
}
void NFS_THISCALL CubicCameraMover_CameraAccelCurve(void* self, float* result) {
    static_cast<CubicCameraMover*>(self)->SampleAcceleration(result);
}
}  // namespace nfs::camera
NFS_BIND_CODE(0x0047cdd0, nfs::camera::CubicCameraMover_CameraAccelCurve);
NFS_DIAGNOSTIC_CODE(0x0047cdd0, nfs::camera::CubicCameraMover_CameraAccelCurve);

#endif
