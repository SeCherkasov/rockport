#if defined(__i386__)
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/legacy/wworldpos.h"
#include "core/original_data/shared/objects.h"

namespace nfs::b15 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b15

namespace nfs::world {

// =========================================================== unknown ====

using nfs::b15::At;

// 0x00449320. Three copies of the template at +0x0, +0x10 and +0x20, the
// argument at +0x34, and the dword at +0x30 cleared in two halves.
void* NFS_THISCALL Construct_449320(void* self, [[maybe_unused]] unsigned raw_word) {
    // Keep byte/word store widths, repeated raw template reads and the
    // original EAX=self, ECX=0, EDX=self+0x20 physical reply.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,ecx\n\t"
        "xor ecx,ecx\n\t"
        "mov BYTE PTR [eax+0x2c],cl\n\t"
        "mov BYTE PTR [eax+0x2d],cl\n\t"
        "and DWORD PTR [eax+0x30],0xffff0000\n\t"
        "mov edx,DWORD PTR [esp+0x4]\n\t"
        "mov DWORD PTR [eax+0x34],edx\n\t"
        "push esi\n\t"
        "mov WORD PTR [eax+0x32],cx\n\t"
        "mov esi,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x00, 0x008a2fb4) "]\n\t"
        "mov edx,eax\n\t"
        "mov DWORD PTR [edx],esi\n\t"
        "mov esi,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x04, 0x008a2fb8) "]\n\t"
        "mov DWORD PTR [edx+0x4],esi\n\t"
        "mov esi,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x08, 0x008a2fbc) "]\n\t"
        "mov DWORD PTR [edx+0x8],esi\n\t"
        "mov esi,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x00, 0x008a2fb4) "]\n\t"
        "lea edx,[eax+0x10]\n\t"
        "mov DWORD PTR [edx],esi\n\t"
        "mov esi,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x04, 0x008a2fb8) "]\n\t"
        "mov DWORD PTR [edx+0x4],esi\n\t"
        "mov esi,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x08, 0x008a2fbc) "]\n\t"
        "mov DWORD PTR [edx+0x8],esi\n\t"
        "mov esi,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x00, 0x008a2fb4) "]\n\t"
        "lea edx,[eax+0x20]\n\t"
        "mov DWORD PTR [edx],esi\n\t"
        "mov esi,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x04, 0x008a2fb8) "]\n\t"
        "mov DWORD PTR [edx+0x4],esi\n\t"
        "mov esi,DWORD PTR [" NFS_ASM_AT(nfs_math_vector_constants, +0x08, 0x008a2fbc) "]\n\t"
        "mov DWORD PTR [edx+0x8],esi\n\t"
        "mov DWORD PTR [eax+0x38],ecx\n\t"
        "pop esi\n\t"
        "ret 0x4\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory");
    __builtin_unreachable();
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00449320, nfs::world::Construct_449320);
NFS_DIAGNOSTIC_CODE(0x00449320, nfs::world::Construct_449320);

#else
#include "game/world/legacy/wworldpos.h"
namespace nfs::world {
void* Construct_449320(void* self,unsigned rawWord) {
    auto& position=*static_cast<WWorldPos*>(self);
    position.field_2c=0;position.field_2d=0;position.field_30_bits=0;position.field_34_bits=rawWord;
    position.field_0=0;position.field_4=0;position.field_8=0;
    position.field_10=0;position.field_14=0;position.field_18=0;
    position.field_20=0;position.field_24=0;position.field_28=0;position.field_38=nullptr;
    return self;
}
}
#endif
