#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/math/scalar/turn_units.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/x87.h"
#include "game/ai/goals/aiactionjackknife.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math

namespace nfs::math {
float CirclesMeetOnGround_41a2c0(const float* first_start, const float* first_end, float first_radius, const float* second_start, const float* second_end, float second_radius);;
using CirclesMeetOnGround_41a2c0Fn = float(const float* first_start, const float* first_end, float first_radius, const float* second_start, const float* second_end, float second_radius);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::ai {
long double TurnsToward_41a180(const float* from, const float* heading, const float* target);
}  // namespace nfs::ai
namespace nfs::math {
void TransformVector_401670(const void* vector, const void* matrix, void* out);
void UMath_Cross(const float* a, const float* b, float* out);
}  // namespace nfs::math



// CheckClosing, IsSliding, zAI.obj.

namespace nfs::ai {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00415530, 445 bytes. Whether the car is sliding sideways past its line.
// No when the interface at +0x4C's slot 0x8 answer has state 3 (slot
// 0x58), when its speed (slot 0x90) is below 0.0 or the body's speed
// (slots 0x4, 0x54, 0x2C) below the constant at 0x00890E08 (0x0041556B,
// 0x0041559F: mask 0x5 with jnp, unordered goes on), or with no steering
// object at +0xD8. The heading turn is that object's slot 0x6C answer
// times +0x4 of the +0xE0 object's slot 0x8 answer times 1/(2 pi) at
// 0x00890964, rounded (fstp at 0x004155DE). The sum of the steering's two
// wheel vectors (slot 0x48 with 1 and with 0; fstp at 0x004155F4..
// 0x00415610) is normalised (0x0040FE20). The body's matrix (slot 0x40)
// turns (sin, 0, cos) of the turn times 2 pi (0x00890510; fstp at
// 0x00415659, 0x0041565F) through UMath::Rotate (0x00401670), normalised,
// and crossed with up (UMath::Cross 0x00401870). The magnitude of
// (z + x) + y of that against the wheel sum (0x004156C9: fchs only when
// below 0.0) strictly above 0.15 at 0x008910EC (0x004156D8: mask 0x41 with
// jne) answers yes. Thiscall, no words, `ret`.
using Slide415530GetFn = void* NFS_THISCALL(void* self);
using Slide415530StateFn = int NFS_THISCALL(void* self);
using Slide415530ValueFn = long double NFS_THISCALL(void* self);
using Slide415530WheelFn = const float* NFS_THISCALL(void* self, int which);
using Slide415530MatrixFn = void NFS_THISCALL(void* self, float* out);
using Slide415530NormaliseFn = float* (const void* from, void* to);
using Slide415530RotateFn = void(const void* vector, const void* matrix,
                                 void* out);
using Slide415530CrossFn = void(const float* a, const float* b, float* out);

__attribute__((naked)) unsigned char NFS_THISCALL IsSliding_415530(void* self) {
    asm(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x74\n\t"
        "push ebx\n\t"
        "push esi\n\t"
        "mov esi,ecx\n\t"
        "mov eax,DWORD PTR [esi+0x4c]\n\t"
        "lea ebx,[esi+0x4c]\n\t"
        "mov ecx,ebx\n\t"
        "call DWORD PTR [eax+0x8]\n\t"
        "mov edx,DWORD PTR [eax]\n\t"
        "mov ecx,eax\n\t"
        "call DWORD PTR [edx+0x58]\n\t"
        "cmp eax,0x3\n\t"
        "je sliding_4156e5\n\t"
        "mov eax,DWORD PTR [ebx]\n\t"
        "mov ecx,ebx\n\t"
        "call DWORD PTR [eax+0x8]\n\t"
        "mov edx,DWORD PTR [eax]\n\t"
        "mov ecx,eax\n\t"
        "call DWORD PTR [edx+0x90]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jnp sliding_4156e5\n\t"
        "mov eax,DWORD PTR [esi+0xd8]\n\t"
        "test eax,eax\n\t"
        "je sliding_4156e5\n\t"
        "mov eax,DWORD PTR [ebx]\n\t"
        "mov ecx,ebx\n\t"
        "call DWORD PTR [eax+0x4]\n\t"
        "mov edx,DWORD PTR [eax]\n\t"
        "mov ecx,eax\n\t"
        "call DWORD PTR [edx+0x54]\n\t"
        "mov edx,DWORD PTR [eax]\n\t"
        "mov ecx,eax\n\t"
        "call DWORD PTR [edx+0x2c]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(rdata_00890E08, +0x0, 0x00890e08) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jnp sliding_4156e5\n\t"
        "mov ecx,DWORD PTR [esi+0xe0]\n\t"
        "mov eax,DWORD PTR [ecx]\n\t"
        "push edi\n\t"
        "call DWORD PTR [eax+0x8]\n\t"
        "mov ecx,DWORD PTR [eax+0x4]\n\t"
        "mov DWORD PTR [esp+0xc],ecx\n\t"
        "mov ecx,DWORD PTR [esi+0xd8]\n\t"
        "mov edx,DWORD PTR [ecx]\n\t"
        "call DWORD PTR [edx+0x6c]\n\t"
        "fld DWORD PTR [esp+0xc]\n\t"
        "fmul DWORD PTR [" NFS_ASM_AT(sharedTurnsPerRadian, +0x0, 0x00890964) "]\n\t"
        "mov esi,DWORD PTR [esi+0xd8]\n\t"
        "mov eax,DWORD PTR [esi]\n\t"
        "push 0x1\n\t"
        "fmulp st(1),st\n\t"
        "mov ecx,esi\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "call DWORD PTR [eax+0x48]\n\t"
        "mov edx,DWORD PTR [esi]\n\t"
        "push 0x0\n\t"
        "mov ecx,esi\n\t"
        "mov edi,eax\n\t"
        "call DWORD PTR [edx+0x48]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fadd DWORD PTR [edi]\n\t"
        "fstp DWORD PTR [esp+0x1c]\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "fadd DWORD PTR [edi+0x4]\n\t"
        "fstp DWORD PTR [esp+0x20]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "lea eax,[esp+0x1c]\n\t"
        "fadd DWORD PTR [edi+0x8]\n\t"
        "push eax\n\t"
        "mov ecx,eax\n\t"
        "push ecx\n\t"
        "fstp DWORD PTR [esp+0x2c]\n\t"
        "call " NFS_ASM_CODE(4259360) "\n\t"
        "mov edx,DWORD PTR [ebx]\n\t"
        "add esp,0x8\n\t"
        "mov ecx,ebx\n\t"
        "call DWORD PTR [edx+0x4]\n\t"
        "mov edx,DWORD PTR [eax]\n\t"
        "mov ecx,eax\n\t"
        "call DWORD PTR [edx+0x54]\n\t"
        "mov edx,DWORD PTR [eax]\n\t"
        "lea ecx,[esp+0x40]\n\t"
        "push ecx\n\t"
        "mov ecx,eax\n\t"
        "call DWORD PTR [edx+0x40]\n\t"
        "fld DWORD PTR [esp+0xc]\n\t"
        "fmul DWORD PTR [nfs_math_turn_units]\n\t"
        "lea edx,[esp+0x10]\n\t"
        "push edx\n\t"
        "lea eax,[esp+0x44]\n\t"
        "fld st(0)\n\t"
        "push eax\n\t"
        "fsin \n\t"
        "mov ecx,edx\n\t"
        "push ecx\n\t"
        "mov DWORD PTR [esp+0x20],0x0\n\t"
        "fstp DWORD PTR [esp+0x1c]\n\t"
        "fcos \n\t"
        "fstp DWORD PTR [esp+0x24]\n\t"
        "call " NFS_ASM_CODE(4200048) "\n\t"
        "lea edx,[esp+0x1c]\n\t"
        "push edx\n\t"
        "mov eax,edx\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4259360) "\n\t"
        "lea ecx,[esp+0x48]\n\t"
        "push ecx\n\t"
        "lea edx,[esp+0x28]\n\t"
        "push edx\n\t"
        "lea eax,[esp+0x44]\n\t"
        "mov DWORD PTR [esp+0x44],0x0\n\t"
        "mov DWORD PTR [esp+0x48],0x3f800000\n\t"
        "mov DWORD PTR [esp+0x4c],0x0\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4200560) "\n\t"
        "fld DWORD PTR [esp+0x5c]\n\t"
        "fmul DWORD PTR [esp+0x44]\n\t"
        "add esp,0x20\n\t"
        "fld DWORD PTR [esp+0x34]\n\t"
        "pop edi\n\t"
        "fmul DWORD PTR [esp+0x18]\n\t"
        "faddp st(1),st\n\t"
        "fld DWORD PTR [esp+0x34]\n\t"
        "fmul DWORD PTR [esp+0x1c]\n\t"
        "faddp st(1),st\n\t"
        "fcom DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp sliding_4156d0\n\t"
        "fchs \n\t"
        "sliding_4156d0:\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedFloat0p15, +0x0, 0x008910ec) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jne sliding_4156e5\n\t"
        "pop esi\n\t"
        "mov al,0x1\n\t"
        "pop ebx\n\t"
        "add esp,0x74\n\t"
        "ret \n\t"
        "sliding_4156e5:\n\t"
        "pop esi\n\t"
        "xor al,al\n\t"
        "pop ebx\n\t"
        "add esp,0x74\n\t"
        "ret \n\t"
        ".att_syntax prefix");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00415530, nfs::ai::IsSliding_415530);
NFS_DIAGNOSTIC_CODE(0x00415530, nfs::ai::IsSliding_415530);
