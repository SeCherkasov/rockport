#if defined(__i386__)
#include "core/hook.h"
#include "core/original.h"
#include "game/world/collision/wcollisionmgr.h"
#include "core/original_data/shared/objects.h"

namespace nfs::world {

// 0x004048C0: 20 direct sites in 19 known caller functions. Keep the raw
// identity reads, ordered stores and original physical EAX/ECX/EDX reply.
void* NFS_THISCALL Construct_4048c0([[maybe_unused]] void* self) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x20\n\t"
        "mov edx,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x1c, 0x008a2fd0) "]\n\t"  // 0x008A2FD0
        "mov eax,ecx\n\t"
        "mov DWORD PTR [ecx],edx\n\t"
        "mov edx,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x20, 0x008a2fd4) "]\n\t"  // 0x008A2FD4
        "mov DWORD PTR [ecx+0x4],edx\n\t"
        "mov edx,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x24, 0x008a2fd8) "]\n\t"  // 0x008A2FD8
        "mov DWORD PTR [ecx+0x8],edx\n\t"
        "mov edx,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x28, 0x008a2fdc) "]\n\t"  // 0x008A2FDC
        "mov DWORD PTR [ecx+0xc],edx\n\t"
        "mov edx,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x1c, 0x008a2fd0) "]\n\t"  // 0x008A2FD0
        "lea ecx,[eax+0x10]\n\t"
        "mov DWORD PTR [ecx],edx\n\t"
        "mov edx,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x20, 0x008a2fd4) "]\n\t"  // 0x008A2FD4
        "mov DWORD PTR [ecx+0x4],edx\n\t"
        "mov edx,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x24, 0x008a2fd8) "]\n\t"  // 0x008A2FD8
        "mov DWORD PTR [ecx+0x8],edx\n\t"
        "mov edx,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x28, 0x008a2fdc) "]\n\t"  // 0x008A2FDC
        "mov DWORD PTR [ecx+0xc],edx\n\t"
        "xor ecx,ecx\n\t"
        "mov DWORD PTR [esp],ecx\n\t"
        "mov DWORD PTR [esp+0x4],ecx\n\t"
        "mov DWORD PTR [esp+0x8],ecx\n\t"
        "mov DWORD PTR [esp+0xc],ecx\n\t"
        "mov DWORD PTR [esp+0x10],ecx\n\t"
        "mov DWORD PTR [esp+0x14],ecx\n\t"
        "push esi\n\t"
        "mov DWORD PTR [esp+0x1c],ecx\n\t"
        "push edi\n\t"
        "lea edx,[eax+0x20]\n\t"
        "mov DWORD PTR [esp+0x24],ecx\n\t"
        "mov ecx,0x8\n\t"
        "lea esi,[esp+0x8]\n\t"
        "mov edi,edx\n\t"
        "rep movsd\n\t"
        "xor ecx,ecx\n\t"
        "mov DWORD PTR [edx+0x20],ecx\n\t"
        "mov DWORD PTR [edx+0x24],ecx\n\t"
        "pop edi\n\t"
        "mov DWORD PTR [eax+0x48],ecx\n\t"
        "mov DWORD PTR [eax+0x4c],ecx\n\t"
        "mov BYTE PTR [eax+0x50],cl\n\t"
        "mov BYTE PTR [eax+0x51],cl\n\t"
        "mov WORD PTR [eax+0x52],cx\n\t"
        "mov DWORD PTR [eax+0x54],ecx\n\t"
        "pop esi\n\t"
        "add esp,0x20\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x004048c0, nfs::world::Construct_4048c0);
NFS_DIAGNOSTIC_CODE(0x004048c0, nfs::world::Construct_4048c0);

#else
#include "game/world/collision/wcollisionmgr.h"
namespace nfs::world {
void* Construct_4048c0(void* self) {auto& contact=*static_cast<CollisionContact*>(self);contact={};contact.point[3]=0x3f800000u;contact.normal[3]=0x3f800000u;return self;}
}
#endif
