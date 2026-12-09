#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// 0x0076C810, 412 bytes, thiscall, `ret 0x18` -- `this` in ecx (kept at
// 0x0076C820 as `mov [esp+0x10],ecx`) and six stack words. One caller,
// 0x0076CC10, which pushes at 0x0076CDD4..0x0076CDEC in the order that makes
// the six words below: a transform, the point being asked about, the base the
// record's shorts are measured from, the record itself, a float to fill in and
// a span to fill in.
//
// The body walks the strip of triangles a record holds and answers with the
// one whose plane sits nearest under the point.
//
// Argument slots are reused as locals here, which is legal for the callee
// because `ret 0x18` snaps them off: the low byte of the fourth word -- the
// record, already in ebx by then -- is the "found anything" flag, cleared at
// 0x0076C845, set at 0x0076C951 and read back at 0x0076C976 and 0x0076C9A1.
//
// The refusal at the head is part of the body: 0x0076C81A takes the record's
// word at +0xE against the whole dword at the object's base and returns false
// when they meet (0x0076C826). The count comes from the record's word at +0x6
// less two (0x0076C84E) -- a strip of N points is N-2 triangles -- and nothing
// runs at all when that is not positive (0x0076C88D).
//
// The strip is carried in one thirty-byte block. 0x00762530 fills all three
// points of it for triangle nought; after that each turn calls 0x00762640,
// which shifts +0x10 into +0x00 and +0x20 into +0x10 and unpacks the next
// point into +0x20. That is why only the third point is transformed inside
// the loop (0x0076C89C): the first two were transformed before it
// (0x0076C875, 0x0076C883) and each later second point is a third point that
// has already been through the transform.
//
// Per triangle: 0x00762D00 asks whether the point falls inside it looking
// down; 0x00763D40 hands back the upward normal, and it takes its two
// arguments in eax and esi rather than on the stack; the raw call below
// retains their original preparation. The height of the plane under the point is then
//
//     third.y - ((point.z - third.z) * n.z + (point.x - third.x) * n.x) / n.y
//
// at 0x0076C8E5..0x0076C900, in that order of the two products, and it is the
// third point's own y when the normal has no y at all -- `fucompp` against
// 0x00890968 (0.0) with mask 0x44 at 0x0076C8D6, where only "equal" leaves one
// bit of the pair set and so only "equal" falls through the `jp` to 0x0076C8DF.
//
// The answer kept is the smallest positive-side difference. Both tests are
// plain: mask 0x5 with `jp` at 0x0076C923 keeps only "less", and mask 0x41
// with `jne` at 0x0076C934 keeps only "greater", so an unordered difference is
// dropped by either, exactly as `<` and `>` drop a NaN in C++. The floor is
// 0x00890DA8, which is -1.0. A triangle whose second flag byte meets the low
// byte of the object's base word is passed over (0x0076C941).
//
// The out float is written on every turn that gets as far as the plane
// (0x0076C917) and then written again at the end with the best (0x0076C99F),
// so what it holds when nothing was found is the 1e38 the search started from
// (0x0076C86D). The out span is filled from the winning index by a second call
// to 0x00762530 (0x0076C98F), and only when something was found.

namespace nfs::math {
bool NFS_THISCALL PickNearestSpanUnderPoint_76c810(void* self, [[maybe_unused]] const void* transform, [[maybe_unused]] const float* point, [[maybe_unused]] const float* base, [[maybe_unused]] void* record, [[maybe_unused]] float* nearest, [[maybe_unused]] void* outSpan) {
    // Retain the original scratch frame, found byte in the incoming record
    // word, x87 plane calculation and implicit-register normal call.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x4c\n\t"
        "mov edx,DWORD PTR [ecx]\n\t"
        "push ebx\n\t"
        "mov ebx,DWORD PTR [esp+0x60]\n\t"
        "movzx eax,WORD PTR [ebx+0xe]\n\t"
        "test edx,eax\n\t"
        "mov DWORD PTR [esp+0x10],ecx\n\t"
        "je L_0076c82f_%=\n\t"
        "xor al,al\n\t"
        "pop ebx\n\t"
        "add esp,0x4c\n\t"
        "ret 0x18\n\t"
        "L_0076c82f_%=:\n\t"
        "mov edx,DWORD PTR [esp+0x5c]\n\t"
        "push ebp\n\t"
        "push esi\n\t"
        "push edi\n\t"
        "movzx edi,WORD PTR [ebx+0x6]\n\t"
        "lea ecx,[esp+0x2c]\n\t"
        "push ecx\n\t"
        "xor ebp,ebp\n\t"
        "push edx\n\t"
        "push ebp\n\t"
        "mov ecx,ebx\n\t"
        "mov BYTE PTR [esp+0x78],0x0\n\t"
        "mov DWORD PTR [esp+0x24],ebp\n\t"
        "sub edi,0x2\n\t"
        "mov BYTE PTR [esp+0x64],0x0\n\t"
        "mov BYTE PTR [esp+0x65],0x0\n\t"
        "call " NFS_ASM_CODE(7742768) "\n\t"  // 0x00762530
        "mov esi,DWORD PTR [esp+0x60]\n\t"
        "lea eax,[esp+0x2c]\n\t"
        "push eax\n\t"
        "mov ecx,eax\n\t"
        "push esi\n\t"
        "push ecx\n\t"
        "mov DWORD PTR [esp+0x20],0x7e967699\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"  // 0x00486610
        "lea edx,[esp+0x48]\n\t"
        "push edx\n\t"
        "mov eax,edx\n\t"
        "push esi\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"  // 0x00486610
        "add esp,0x18\n\t"
        "cmp edi,ebp\n\t"
        "jle L_0076c994_%=\n\t"
        "L_0076c893_%=:\n\t"
        "lea ecx,[esp+0x4c]\n\t"
        "push ecx\n\t"
        "mov edx,ecx\n\t"
        "push esi\n\t"
        "push edx\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"  // 0x00486610
        "mov ecx,DWORD PTR [esp+0x70]\n\t"
        "lea eax,[esp+0x38]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(7744768) "\n\t"  // 0x00762D00
        "add esp,0x14\n\t"
        "test al,al\n\t"
        "je L_0076c956_%=\n\t"
        "lea eax,[esp+0x2c]\n\t"
        "lea esi,[esp+0x20]\n\t"
        "call " NFS_ASM_CODE(7748928) "\n\t"  // 0x00763D40
        "fld DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fld DWORD PTR [esp+0x24]\n\t"
        "fucompp\n\t"
        "fnstsw ax\n\t"
        "test ah,0x44\n\t"
        "mov eax,DWORD PTR [esp+0x64]\n\t"
        "jp L_0076c8e5_%=\n\t"
        "fld DWORD PTR [esp+0x50]\n\t"
        "jmp L_0076c904_%=\n\t"
        "L_0076c8e5_%=:\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fsub DWORD PTR [esp+0x54]\n\t"
        "fmul DWORD PTR [esp+0x28]\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fsub DWORD PTR [esp+0x4c]\n\t"
        "fmul DWORD PTR [esp+0x20]\n\t"
        "faddp st(1),st\n\t"
        "fdiv DWORD PTR [esp+0x24]\n\t"
        "fsubr DWORD PTR [esp+0x50]\n\t"
        "L_0076c904_%=:\n\t"
        "fld DWORD PTR [eax+0x4]\n\t"
        "mov eax,DWORD PTR [esp+0x70]\n\t"
        "fsub st,st(1)\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "mov edx,DWORD PTR [esp+0x10]\n\t"
        "fstp st(0)\n\t"
        "mov DWORD PTR [eax],edx\n\t"
        "fld DWORD PTR [esp+0x10]\n\t"
        "fcomp DWORD PTR [esp+0x14]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp L_0076c956_%=\n\t"
        "fld DWORD PTR [esp+0x10]\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(earlySharedFloatNegativeOne, +0x0, 0x00890da8) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jne L_0076c956_%=\n\t"
        "mov edx,DWORD PTR [esp+0x1c]\n\t"
        "mov cl,BYTE PTR [esp+0x59]\n\t"
        "test BYTE PTR [edx],cl\n\t"
        "jne L_0076c956_%=\n\t"
        "mov eax,DWORD PTR [esp+0x10]\n\t"
        "mov DWORD PTR [esp+0x18],ebp\n\t"
        "mov DWORD PTR [esp+0x14],eax\n\t"
        "mov BYTE PTR [esp+0x6c],0x1\n\t"
        "L_0076c956_%=:\n\t"
        "inc ebp\n\t"
        "cmp ebp,edi\n\t"
        "jge L_0076c976_%=\n\t"
        "mov edx,DWORD PTR [esp+0x68]\n\t"
        "lea ecx,[esp+0x2c]\n\t"
        "push ecx\n\t"
        "push edx\n\t"
        "push ebp\n\t"
        "mov ecx,ebx\n\t"
        "call " NFS_ASM_CODE(7743040) "\n\t"  // 0x00762640
        "mov esi,DWORD PTR [esp+0x60]\n\t"
        "jmp L_0076c893_%=\n\t"
        "L_0076c976_%=:\n\t"
        "mov al,BYTE PTR [esp+0x6c]\n\t"
        "test al,al\n\t"
        "je L_0076c994_%=\n\t"
        "mov eax,DWORD PTR [esp+0x74]\n\t"
        "mov ecx,DWORD PTR [esp+0x68]\n\t"
        "mov edx,DWORD PTR [esp+0x18]\n\t"
        "push eax\n\t"
        "push ecx\n\t"
        "push edx\n\t"
        "mov ecx,ebx\n\t"
        "call " NFS_ASM_CODE(7742768) "\n\t"  // 0x00762530
        "L_0076c994_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x14]\n\t"
        "mov ecx,DWORD PTR [esp+0x70]\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "pop ebp\n\t"
        "mov DWORD PTR [ecx],eax\n\t"
        "mov al,BYTE PTR [esp+0x60]\n\t"
        "pop ebx\n\t"
        "add esp,0x4c\n\t"
        "ret 0x18\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0076c810, nfs::math::PickNearestSpanUnderPoint_76c810);
NFS_DIAGNOSTIC_CODE(0x0076c810, nfs::math::PickNearestSpanUnderPoint_76c810);
