#if defined(__i386__)
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/camera/controllers/camera_aim_frame.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::camera {

void BuildTransformFromAngles_46b7e0(void* matrix, const void* angles) {
    // Keep each angle product on x87 through the CRT conversion and retain
    // all nineteen outgoing words until the final matrix publication.
    alignas(16) unsigned scratch[32];
    void* slots = scratch;
    asm volatile(
        "xorl %%eax, %%eax\n\t"
        "movl $0x3f800000, %%ecx\n\t"
        "movl %%ecx, 0(%%esi)\n\t"
        "movl %%eax, 4(%%esi)\n\t"
        "movl %%eax, 8(%%esi)\n\t"
        "movl %%eax, 12(%%esi)\n\t"
        "movl %%eax, 16(%%esi)\n\t"
        "movl %%ecx, 20(%%esi)\n\t"
        "movl %%eax, 24(%%esi)\n\t"
        "movl %%eax, 28(%%esi)\n\t"
        "movl %%eax, 32(%%esi)\n\t"
        "movl %%eax, 36(%%esi)\n\t"
        "movl %%ecx, 40(%%esi)\n\t"
        "movl %%eax, 44(%%esi)\n\t"
        "movl %%eax, 48(%%esi)\n\t"
        "movl %%eax, 52(%%esi)\n\t"
        "movl %%eax, 56(%%esi)\n\t"
        "movl %%ecx, 60(%%esi)\n\t"
        "flds 4(%%edi)\n\t"
        "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "movl %%eax, %%ecx\n\t"
        "movl $0xb60b60b7, %%eax\n\t"
        "imull %%ecx\n\t"
        "addl %%ecx, %%edx\n\t"
        "sarl $8, %%edx\n\t"
        "movl %%edx, %%eax\n\t"
        "shrl $31, %%eax\n\t"
        "addl %%edx, %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%esi\n\t"
        "pushl %%esi\n\t"
        "call " NFS_ASM_CODE(7068960) "\n\t"
        "flds (%%edi)\n\t"
        "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "movl %%eax, %%ecx\n\t"
        "movl $0xb60b60b7, %%eax\n\t"
        "imull %%ecx\n\t"
        "addl %%ecx, %%edx\n\t"
        "sarl $8, %%edx\n\t"
        "movl %%edx, %%ecx\n\t"
        "shrl $31, %%ecx\n\t"
        "addl %%edx, %%ecx\n\t"
        "pushl %%ecx\n\t"
        "pushl %%esi\n\t"
        "pushl %%esi\n\t"
        "call " NFS_ASM_CODE(7068592) "\n\t"
        "movl 8(%%edi), %%edx\n\t"
        "leal 0x20(%%ebx), %%eax\n\t"
        "pushl %%eax\n\t"
        "pushl %%esi\n\t"
        "pushl %%esi\n\t"
        "movl $0, 0x20(%%ebx)\n\t"
        "movl $0, 0x24(%%ebx)\n\t"
        "movl %%edx, 0x28(%%ebx)\n\t"
        "call " NFS_ASM_CODE(7069008) "\n\t"
        "leal 0x40(%%ebx), %%ecx\n\t"
        "pushl %%esi\n\t"
        "pushl %%ecx\n\t"
        "call " NFS_ASM_CODE(7069280) "\n\t"
        "flds 12(%%edi)\n\t"
        "movl 0x70(%%ebx), %%edx\n\t"
        "fmuls " NFS_FIXED_POINT16_SCALE_ASM "\n\t"
        "movl 0x74(%%ebx), %%eax\n\t"
        "movl 0x78(%%ebx), %%ecx\n\t"
        "movl %%edx, 0x10(%%ebx)\n\t"
        "movl %%eax, 0x14(%%ebx)\n\t"
        "movl %%ecx, 0x18(%%ebx)\n\t"
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"
        "movl %%eax, %%ecx\n\t"
        "movl $0xb60b60b7, %%eax\n\t"
        "imull %%ecx\n\t"
        "addl %%ecx, %%edx\n\t"
        "sarl $8, %%edx\n\t"
        "movl %%edx, %%eax\n\t"
        "shrl $31, %%eax\n\t"
        "addl %%edx, %%eax\n\t"
        "pushl %%eax\n\t"
        "leal 0x20(%%edi), %%ecx\n\t"
        "pushl %%ecx\n\t"
        "leal 0x10(%%ebx), %%ecx\n\t"
        "pushl %%ecx\n\t"
        "leal 0x30(%%ebx), %%edx\n\t"
        "pushl %%edx\n\t"
        "call %c[aim]\n\t"
        "leal 0x30(%%ebx), %%eax\n\t"
        "pushl %%eax\n\t"
        "leal 0x20(%%edi), %%ecx\n\t"
        "pushl %%ecx\n\t"
        "leal 0x10(%%ebx), %%ecx\n\t"
        "pushl %%ecx\n\t"
        "pushl %%esi\n\t"
        "call " NFS_ASM_CODE(7139488) "\n\t"
        "addl $0x4c, %%esp\n\t"
        : "+S"(matrix), "+D"(angles), "+b"(slots), "+m"(scratch)
        : [aim] "i"(&CameraAimFrame::TurnForwardEntry)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace nfs::camera

NFS_BIND_CODE(0x0046b7e0, nfs::camera::BuildTransformFromAngles_46b7e0);
NFS_DIAGNOSTIC_CODE(0x0046b7e0, nfs::camera::BuildTransformFromAngles_46b7e0);
#else
#include "game/camera/views/frame_publication.h"
#include "game/camera/controllers/camera_aim_frame.h"
#include "game/math/matrices/matrix.h"
#include "game/math/vectors/vector_transform.h"
#include "game/math/scalar/integer_conversion.h"
#include <cstring>
namespace nfs::camera {
void* InvertRigidTransform_6bde60(void*, const void*);
void BuildTransformFromAngles_46b7e0(void* matrix, const void* angles) {
    auto* output = static_cast<float*>(matrix);
    const auto* input = static_cast<const float*>(angles);
    for (unsigned i = 0; i < 16; ++i) output[i] = i % 5 == 0 ? 1 : 0;
    const auto packed = [](float value) {
        return math::WithPrecision([&]<class Real>() {
            const int integer = math::IntegerConversion::ToInt32(Real(value) * Real(65536));
            return static_cast<unsigned>(integer / 360);
        });
    };
    math::eRotateZ(output, output, packed(input[1]));
    math::eRotateX(output, output, packed(input[0]));
    const float translation[]{0, 0, input[2]};
    math::MultiplyByTranslation_6bdd50(output, output, translation);
    float inverse[16];
    InvertRigidTransform_6bde60(inverse, output);
    float origin[3]; std::memcpy(origin, inverse + 12, sizeof origin);
    float up[4];
    const unsigned roll = packed(input[3]);
    CameraAimFrame::TurnForward(up, origin, input + 8, roll);
    math::BuildLookAtMatrix(output, origin, input + 8, up);
}
}
#endif
