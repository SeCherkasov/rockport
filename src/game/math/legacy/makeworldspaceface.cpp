#if defined(__x86_64__)
#include "game/math/legacy/geometry_extra.h"
#include "game/math/transforms/transform.h"
#include <cstring>
namespace nfs::math {
void MakeWorldSpaceFace_763b40(void* face,const void* local,const void* matrix) {
    float inverse[16];
    std::memcpy(inverse,matrix,sizeof(inverse));
    InvertRigidTransformInPlace(inverse);
    auto* out=static_cast<unsigned char*>(face);
    const auto* in=static_cast<const unsigned char*>(local);
    std::memmove(out+0x2c,in+0x2c,2);
    std::memmove(out+0x1c,in+0x1c,4);
    for(unsigned index=0;index<3;++index)
        TransformPoint(reinterpret_cast<const float*>(in+index*16),inverse,
                       reinterpret_cast<float*>(out+index*16));
}
}
#else
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {

// 0x00763B40, 109 bytes. MakeWorldSpaceFace: carry the face's +0x2C
// word and +0x1C word over and move its three points (+0x00, +0x10,
// +0x20) by the inverse of `matrix`. cdecl, ret.
void MakeWorldSpaceFace_763b40([[maybe_unused]] void* face, [[maybe_unused]] const void* local,
                               [[maybe_unused]] const void* matrix) {
    // Retain the original frame, DF-dependent copy, pending outgoing words
    // and physical replies from the three point-transform calls.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x40\n\t"
        "push esi\n\t"
        "mov esi,DWORD PTR [esp+0x50]\n\t"
        "push edi\n\t"
        "lea eax,[esp+0x8]\n\t"
        "mov ecx,0x10\n\t"
        "lea edi,[esp+0x8]\n\t"
        "push eax\n\t"
        "rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]\n\t"
        "call " NFS_ASM_CODE(6065344) "\n\t"  // 0x005C8CC0
        "mov esi,DWORD PTR [esp+0x54]\n\t"
        "mov edi,DWORD PTR [esp+0x50]\n\t"
        "mov cx,WORD PTR [esi+0x2c]\n\t"
        "push edi\n\t"
        "lea eax,[esp+0x10]\n\t"
        "mov WORD PTR [edi+0x2c],cx\n\t"
        "mov edx,DWORD PTR [esi+0x1c]\n\t"
        "push eax\n\t"
        "push esi\n\t"
        "mov DWORD PTR [edi+0x1c],edx\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"  // 0x00486610
        "lea ecx,[edi+0x10]\n\t"
        "push ecx\n\t"
        "lea edx,[esp+0x1c]\n\t"
        "push edx\n\t"
        "lea eax,[esi+0x10]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"  // 0x00486610
        "add edi,0x20\n\t"
        "push edi\n\t"
        "lea ecx,[esp+0x28]\n\t"
        "push ecx\n\t"
        "add esi,0x20\n\t"
        "push esi\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"  // 0x00486610
        "add esp,0x28\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "add esp,0x40\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00763b40, nfs::math::MakeWorldSpaceFace_763b40);
NFS_DIAGNOSTIC_CODE(0x00763b40, nfs::math::MakeWorldSpaceFace_763b40);

#endif
