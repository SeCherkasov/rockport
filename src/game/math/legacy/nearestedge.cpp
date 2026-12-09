#if defined(__i386__)
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
bool IntersectSegmentsXZ(const void* first, const void* second, void* result);
void CrossProduct_444dc0(const float* a, const float* b, float* out);
void InvertRigidTransformInPlace(void* matrix);
void TransformPoint(const float* point, const void* matrix, float* result);
}  // namespace nfs::math
namespace nfs::sweep04 {
void NFS_THISCALL CopyExtended_7632b0(void* self, void* dest, unsigned char flag);
}  // namespace nfs::sweep04



// 0x007732B0, 925 bytes, thiscall, `ret 0xc` -- `this` in ecx (spilled at
// 0x007732B8) and three stack words: a group of objects, the query segment,
// and the record to fill in. One caller, 0x007854B0.
//
// The body walks every object of the group, and inside each object every edge
// of its table, and keeps the edge whose crossing with the query segment lies
// nearest the segment's own start. What it fills in is a contact: where the
// crossing is, which edge and which object it belongs to, and an outward
// normal turned to face the query.
//
// -- the frame -------------------------------------------------------------
//
// Four things live across the whole walk, at [esp+0x10], [esp+0x14],
// [esp+0x18] and [esp+0x2c] of the settled frame:
//
//   best         the squared distance so far, seeded at 0x007732D5 with the
//                immediate 0x7E967699, which is 1e38 exactly
//   iterator     the pointer being walked, from [group+0x4] to [group+0x8]
//   bestEdge     the winning edge, cleared to nought at 0x007732D1 and the
//                only thing the tail asks about
//   end          the far end of the group
//
// and the winning object rides in edi, cleared at 0x007732CD and written only
// on the branch that takes an edge (0x00773421).
//
// -- one object ------------------------------------------------------------
//
// The object's table hangs off [object+0x1c]; an object without one, or with
// no edges at all, is passed over (0x007732FB, 0x00773308). The header holds
// the edge count in the word at +0x4, the offset of the edges in the word at
// +0x2, and the offset of a second table -- one word per edge slot -- in the
// word at +0x6. Edges begin at header + word[+0x2] + 0x10 and are 0x20 bytes
// each: two points sixteen bytes apart, each point three floats and a fourth
// word that is not a float at all. Of that fourth word the low byte is a slot
// into the second table and the byte above it is a mask.
//
// The query is carried into the object's own frame before the edges are
// touched. 0x007632B0 builds the object's four-by-four (0x00773315) and
// 0x00486610 carries both ends of the query through it (0x0077332C,
// 0x00773342) into one thirty-two byte block: the first end at [esp+0x78],
// the second at [esp+0x88], sixteen bytes apart, which is the shape
// 0x00767280 wants.
//
// -- one edge --------------------------------------------------------------
//
// An edge whose mask byte meets the low byte of the object's own word at
// [this] is passed over (0x00773365). What is left goes to 0x00767280, which
// answers whether the two segments cross looking down and where.
//
// The crossing then has to fall between the edge's two ends in height, and
// the original spells that out twice rather than sorting once. Every one of
// the four tests reads plainly, mask by mask:
//
//   0x00773391  mask 0x5 with `jp`   -- low  = (a < b) ? a : b
//   0x007733A8  mask 0x41 with `jne` -- keep only  y > low
//   0x007733B9  mask 0x41 with `jne` -- high = (a > b) ? a : b
//   0x007733D0  mask 0x5 with `jp`   -- keep only  y < high
//
// where a is [edge+0x4] and b is [edge+0x14]. In each of the four an
// unordered pair lands where a NaN lands in C++ under the same operator, so
// none of them needs the doubled form.
//
// The distance is the square of the crossing from the first carried end, and
// it is compared wide: `fcom` at 0x00773406 leaves the sum on the stack and
// only the winner is rounded into the slot by `fstp` at 0x00773415. Mask 0x5
// with `jp` keeps just "less", so an unordered sum loses, as `<` loses in C++.
//
// -- the tail --------------------------------------------------------------
//
// The record's byte at +0x51 is cleared before anything is decided
// (0x0077347B) and set to two only when an edge was taken (0x00773485); the
// answer in al is that byte against nought, and nothing else.
//
// For the winner the object's four-by-four is built a second time, and this
// time MSVC spelled 0x007632B0 out in line (0x00773497..0x00773524) rather
// than calling it -- so the call our side makes there is to 0x00444DC0, the
// cross product inside it, exactly as the original does. 0x005C8CC0 then
// turns the frame around (0x0077352C) and the same 0x00486610 carries the
// winning edge and the crossing back out into the world.
//
// The normal at +0x10 is the edge turned a quarter about the vertical and
// scaled by the second end's fourth word, and the sign test at 0x00773619 --
// mask 0x5 with `jp` -- flips it when the query's start lies on its negative
// side, so it always faces the query.
//
// The two `rep movs` at 0x00773581 and 0x007735BA are one struct copy that
// MSVC put through a stack temporary. Their raw order is retained below.

namespace nfs::math {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Wide(float value) { return value; }

// A word read as bytes, for the places where the same four bytes were put
// down as a float by somebody else and are being carried on unchanged.
inline unsigned WordAt(const void* base, unsigned offset) {
    unsigned value;
    __builtin_memcpy(&value, reinterpret_cast<const char*>(base) + offset,
                     sizeof value);
    return value;
}

// 0x007632B0 -- the object's four-by-four, rows taken off the object and the
// second row either a cross product or (0, 1, 0). Ours:
// nfs::sweep04::CopyExtended_7632b0, hence CodeAt. thiscall, `ret 0x8`.
using FrameFn = void NFS_THISCALL(void* object, void* frame,
                                  unsigned char keepTranslation);

// 0x00486610 -- a point through a full affine frame. Ours:
// nfs::math::TransformPoint, hence CodeAt. cdecl, bare `ret`.
using TransformFn = void(const float* point, const void* frame, float* result);

// 0x00444DC0 -- the cross product of two vectors, fourth word of the
// destination left as it was. Ours: nfs::math::CrossProduct_444dc0, hence
// CodeAt. cdecl, bare `ret`.
using CrossFn = void(const float* first, const float* second, float* result);

// 0x005C8CC0 -- the frame turned around in place. Ours:
// nfs::math::InvertRigidTransformInPlace, hence CodeAt. cdecl, bare `ret`.
using InvertFn = void(void* frame);

// 0x00767280 -- do two segments cross looking down, and where. Ours:
// nfs::math::IntersectSegmentsXZ, hence CodeAt. cdecl, bare `ret`. It fills
// four words: three of the crossing and one set to 1.0f.
using CrossingFn = bool(const void* first, const void* second, void* result);

}  // namespace

bool NFS_THISCALL TakeNearestCrossedEdge_7732b0(
    void* self, [[maybe_unused]] void* group,
    [[maybe_unused]] const float* segment, [[maybe_unused]] void* record) {
    // Keep raw entry words, ordered status gates, x87 depth and delayed copies.
    // The original has no SEH frame; the exact ordinary ABI is retained here.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0xc0\n\t"
        "push ebx\n\t"
        "push ebp\n\t"
        "mov DWORD PTR [esp+0x2c],ecx\n\t"
        "mov ecx,DWORD PTR [esp+0xcc]\n\t"
        "mov eax,DWORD PTR [ecx+0x4]\n\t"
        "mov ecx,DWORD PTR [ecx+0x8]\n\t"
        "push esi\n\t"
        "push edi\n\t"
        "xor esi,esi\n\t"
        "xor edi,edi\n\t"
        "cmp eax,ecx\n\t"
        "mov DWORD PTR [esp+0x18],esi\n\t"
        "mov DWORD PTR [esp+0x10],0x7e967699\n\t"
        "mov DWORD PTR [esp+0x14],eax\n\t"
        "mov DWORD PTR [esp+0x2c],ecx\n\t"
        "je .L7732b0_773472_%=\n\t"
        "jmp .L7732b0_7732f0_%=\n\t"
        "lea ecx,[ecx+0x0]\n\t"
        ".L7732b0_7732f0_%=:\n\t"
        "mov ecx,DWORD PTR [eax]\n\t"
        "mov esi,DWORD PTR [ecx+0x1c]\n\t"
        "test esi,esi\n\t"
        "mov DWORD PTR [esp+0x30],ecx\n\t"
        "je .L7732b0_77345b_%=\n\t"
        "mov bx,WORD PTR [esi+0x4]\n\t"
        "test bx,bx\n\t"
        "jbe .L7732b0_77345b_%=\n\t"
        "push 0x1\n\t"
        "lea eax,[esp+0x3c]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(7746224) "\n\t"
        "mov ebp,DWORD PTR [esp+0xd8]\n\t"
        "lea ecx,[esp+0x78]\n\t"
        "push ecx\n\t"
        "lea edx,[esp+0x3c]\n\t"
        "push edx\n\t"
        "push ebp\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"
        "lea eax,[esp+0x94]\n\t"
        "push eax\n\t"
        "lea ecx,[esp+0x48]\n\t"
        "push ecx\n\t"
        "add ebp,0x10\n\t"
        "push ebp\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"
        "movzx edx,WORD PTR [esi+0x2]\n\t"
        "movzx eax,bx\n\t"
        "add esp,0x18\n\t"
        "test eax,eax\n\t"
        "lea esi,[edx+esi*1+0x10]\n\t"
        "jle .L7732b0_773457_%=\n\t"
        "mov ecx,DWORD PTR [esp+0x34]\n\t"
        "mov ebx,DWORD PTR [ecx]\n\t"
        "mov ebp,eax\n\t"
        ".L7732b0_773365_%=:\n\t"
        "test BYTE PTR [esi+0xd],bl\n\t"
        "jne .L7732b0_77344d_%=\n\t"
        "lea edx,[esp+0x1c]\n\t"
        "push edx\n\t"
        "lea eax,[esp+0x7c]\n\t"
        "push esi\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(7762560) "\n\t"
        "add esp,0xc\n\t"
        "test al,al\n\t"
        "je .L7732b0_77344d_%=\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "fcomp DWORD PTR [esi+0x14]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp .L7732b0_77339b_%=\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "jmp .L7732b0_77339e_%=\n\t"
        ".L7732b0_77339b_%=:\n\t"
        "fld DWORD PTR [esi+0x14]\n\t"
        ".L7732b0_77339e_%=:\n\t"
        "fld DWORD PTR [esp+0x20]\n\t"
        "fcomp st(1)\n\t"
        "fnstsw ax\n\t"
        "fstp st(0)\n\t"
        "test ah,0x41\n\t"
        "jne .L7732b0_77344d_%=\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "fcomp DWORD PTR [esi+0x14]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x41\n\t"
        "jne .L7732b0_7733c3_%=\n\t"
        "fld DWORD PTR [esi+0x4]\n\t"
        "jmp .L7732b0_7733c6_%=\n\t"
        ".L7732b0_7733c3_%=:\n\t"
        "fld DWORD PTR [esi+0x14]\n\t"
        ".L7732b0_7733c6_%=:\n\t"
        "fld DWORD PTR [esp+0x20]\n\t"
        "fcomp st(1)\n\t"
        "fnstsw ax\n\t"
        "fstp st(0)\n\t"
        "test ah,0x5\n\t"
        "jp .L7732b0_77344d_%=\n\t"
        "fld DWORD PTR [esp+0x20]\n\t"
        "fsub DWORD PTR [esp+0x7c]\n\t"
        "fld DWORD PTR [esp+0x24]\n\t"
        "fsub DWORD PTR [esp+0x80]\n\t"
        "fld DWORD PTR [esp+0x1c]\n\t"
        "fsub DWORD PTR [esp+0x78]\n\t"
        "fld st(0)\n\t"
        "fmul st,st(1)\n\t"
        "fld st(2)\n\t"
        "fmul st,st(3)\n\t"
        "faddp st(1),st\n\t"
        "fld st(3)\n\t"
        "fmul st,st(4)\n\t"
        "faddp st(1),st\n\t"
        "fstp st(3)\n\t"
        "fstp st(0)\n\t"
        "fstp st(0)\n\t"
        "fcom DWORD PTR [esp+0x10]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp .L7732b0_77344b_%=\n\t"
        "mov ecx,DWORD PTR [esp+0x1c]\n\t"
        "fstp DWORD PTR [esp+0x10]\n\t"
        "mov edx,DWORD PTR [esp+0x20]\n\t"
        "mov eax,DWORD PTR [esp+0x24]\n\t"
        "mov edi,DWORD PTR [esp+0x30]\n\t"
        "mov DWORD PTR [esp+0x98],ecx\n\t"
        "mov ecx,DWORD PTR [esp+0x28]\n\t"
        "mov DWORD PTR [esp+0x18],esi\n\t"
        "mov DWORD PTR [esp+0x9c],edx\n\t"
        "mov DWORD PTR [esp+0xa0],eax\n\t"
        "mov DWORD PTR [esp+0xa4],ecx\n\t"
        "jmp .L7732b0_77344d_%=\n\t"
        ".L7732b0_77344b_%=:\n\t"
        "fstp st(0)\n\t"
        ".L7732b0_77344d_%=:\n\t"
        "add esi,0x20\n\t"
        "dec ebp\n\t"
        "jne .L7732b0_773365_%=\n\t"
        ".L7732b0_773457_%=:\n\t"
        "mov eax,DWORD PTR [esp+0x14]\n\t"
        ".L7732b0_77345b_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0x2c]\n\t"
        "add eax,0x4\n\t"
        "cmp eax,ecx\n\t"
        "mov DWORD PTR [esp+0x14],eax\n\t"
        "jne .L7732b0_7732f0_%=\n\t"
        "mov esi,DWORD PTR [esp+0x18]\n\t"
        ".L7732b0_773472_%=:\n\t"
        "test esi,esi\n\t"
        "mov ebp,DWORD PTR [esp+0xdc]\n\t"
        "mov BYTE PTR [ebp+0x51],0x0\n\t"
        "je .L7732b0_773636_%=\n\t"
        "mov BYTE PTR [ebp+0x51],0x2\n\t"
        "mov DWORD PTR [ebp+0x54],edi\n\t"
        "mov dl,BYTE PTR [edi+0x12]\n\t"
        "shr dl,1\n\t"
        "and dl,0x1\n\t"
        "mov BYTE PTR [ebp+0x50],dl\n\t"
        "mov eax,DWORD PTR [edi]\n\t"
        "mov ecx,DWORD PTR [edi+0x4]\n\t"
        "mov edx,DWORD PTR [edi+0x8]\n\t"
        "mov DWORD PTR [esp+0x38],eax\n\t"
        "test BYTE PTR [edi+0x12],0x3\n\t"
        "mov DWORD PTR [esp+0x3c],ecx\n\t"
        "mov DWORD PTR [esp+0x40],edx\n\t"
        "mov DWORD PTR [esp+0x44],0x0\n\t"
        "je .L7732b0_7734cd_%=\n\t"
        "lea eax,[esp+0x48]\n\t"
        "push eax\n\t"
        "lea ecx,[edi+0x20]\n\t"
        "push edi\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4476352) "\n\t"
        "add esp,0xc\n\t"
        "jmp .L7732b0_7734e5_%=\n\t"
        ".L7732b0_7734cd_%=:\n\t"
        "mov DWORD PTR [esp+0x48],0x0\n\t"
        "mov DWORD PTR [esp+0x4c],0x3f800000\n\t"
        "mov DWORD PTR [esp+0x50],0x0\n\t"
        ".L7732b0_7734e5_%=:\n\t"
        "mov edx,DWORD PTR [edi+0x20]\n\t"
        "mov eax,DWORD PTR [edi+0x24]\n\t"
        "mov ecx,DWORD PTR [edi+0x28]\n\t"
        "mov DWORD PTR [esp+0x58],edx\n\t"
        "mov edx,DWORD PTR [edi+0x30]\n\t"
        "mov DWORD PTR [esp+0x68],edx\n\t"
        "mov DWORD PTR [esp+0x5c],eax\n\t"
        "mov eax,DWORD PTR [edi+0x34]\n\t"
        "mov DWORD PTR [esp+0x60],ecx\n\t"
        "mov ecx,DWORD PTR [edi+0x38]\n\t"
        "lea edx,[esp+0x38]\n\t"
        "push edx\n\t"
        "mov DWORD PTR [esp+0x58],0x0\n\t"
        "mov DWORD PTR [esp+0x68],0x0\n\t"
        "mov DWORD PTR [esp+0x70],eax\n\t"
        "mov DWORD PTR [esp+0x74],ecx\n\t"
        "mov DWORD PTR [esp+0x78],0x3f800000\n\t"
        "call " NFS_ASM_CODE(6065344) "\n\t"
        "lea eax,[esp+0x7c]\n\t"
        "push eax\n\t"
        "lea ecx,[esp+0x40]\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"
        "lea edx,[esp+0x98]\n\t"
        "push edx\n\t"
        "lea eax,[esp+0x4c]\n\t"
        "push eax\n\t"
        "lea ecx,[esi+0x10]\n\t"
        "push ecx\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"
        "mov eax,DWORD PTR [esi+0x1c]\n\t"
        "mov edx,DWORD PTR [esi+0xc]\n\t"
        "mov DWORD PTR [esp+0xb0],eax\n\t"
        "mov eax,DWORD PTR [edi+0x1c]\n\t"
        "mov DWORD PTR [esp+0xa0],edx\n\t"
        "mov ecx,0x8\n\t"
        "lea esi,[esp+0x94]\n\t"
        "lea edi,[esp+0xc4]\n\t"
        "rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]\n\t"
        "movzx ecx,dl\n\t"
        "movzx edx,WORD PTR [eax+0x6]\n\t"
        "add edx,eax\n\t"
        "movzx eax,WORD PTR [eax+0x2]\n\t"
        "lea ecx,[edx+ecx*4+0x10]\n\t"
        "mov edx,DWORD PTR [eax+ecx*1]\n\t"
        "mov eax,DWORD PTR [esp+0x2c]\n\t"
        "lea ebx,[ebp+0x20]\n\t"
        "mov DWORD PTR [esp+0xe4],edx\n\t"
        "mov DWORD PTR [esp+0xe8],eax\n\t"
        "mov ecx,0xa\n\t"
        "lea esi,[esp+0xc4]\n\t"
        "mov edi,ebx\n\t"
        "rep movs DWORD PTR es:[edi],DWORD PTR ds:[esi]\n\t"
        "push ebp\n\t"
        "lea ecx,[esp+0x58]\n\t"
        "push ecx\n\t"
        "lea edx,[esp+0xbc]\n\t"
        "push edx\n\t"
        "call " NFS_ASM_CODE(4744720) "\n\t"
        "mov DWORD PTR [ebp+0xc],0x3f800000\n\t"
        "fld DWORD PTR [ebx+0x1c]\n\t"
        "add esp,0x28\n\t"
        "fld DWORD PTR [ebx+0x18]\n\t"
        "xor eax,eax\n\t"
        "fsub DWORD PTR [ebx+0x8]\n\t"
        "mov DWORD PTR [ebp+0x14],eax\n\t"
        "fmul st,st(1)\n\t"
        "fstp DWORD PTR [ebp+0x10]\n\t"
        "fld DWORD PTR [ebx+0x10]\n\t"
        "fsub DWORD PTR [ebx]\n\t"
        "fmul st,st(1)\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [ebp+0x18]\n\t"
        "mov DWORD PTR [ebp+0x1c],eax\n\t"
        "mov eax,DWORD PTR [esp+0xd8]\n\t"
        "fstp st(0)\n\t"
        "fld DWORD PTR [eax]\n\t"
        "fsub DWORD PTR [ebp+0x0]\n\t"
        "fld DWORD PTR [eax+0x8]\n\t"
        "fsub DWORD PTR [ebp+0x8]\n\t"
        "fmul DWORD PTR [ebp+0x18]\n\t"
        "fxch st(1)\n\t"
        "fmul DWORD PTR [ebp+0x10]\n\t"
        "faddp st(1),st\n\t"
        "fcomp DWORD PTR [" NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "]\n\t"
        "fnstsw ax\n\t"
        "test ah,0x5\n\t"
        "jp .L7732b0_773636_%=\n\t"
        "fld DWORD PTR [ebp+0x10]\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [ebp+0x10]\n\t"
        "fld DWORD PTR [ebp+0x18]\n\t"
        "fchs\n\t"
        "fstp DWORD PTR [ebp+0x18]\n\t"
        ".L7732b0_773636_%=:\n\t"
        "mov cl,BYTE PTR [ebp+0x51]\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "xor eax,eax\n\t"
        "test cl,cl\n\t"
        "pop ebp\n\t"
        "setne al\n\t"
        "pop ebx\n\t"
        "add esp,0xc0\n\t"
        "ret 0xc\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00773170, 314 bytes, thiscall, `ret 0xc` -- `this` in ecx (spilled at
// 0x0077318D) and three stack words: the barrier list, the query segment and
// the record to fill in. One caller, 0x00773330.
//
// The same shape as TakeNearestCrossedEdge_7732b0 above, one level shallower:
// there is no group of objects to walk and no frame to carry the query into,
// only a flat list of barriers, each 0x28 bytes, from [list+0x4] to
// [list+0x8]. The far end is read again on every turn (0x00773182 and
// 0x00773276) although nothing in the loop moves it, and that is written out
// as it stands. The byte at [this] is read again on every turn as well
// (0x007731A0), and a barrier whose byte at +0xD shares a bit with it is
// passed over (0x007731A7).
//
// What survives goes to 0x00767280, the crossing of two segments looking
// down, and then through two bounds on the crossing's second component: it
// has to stand strictly inside the barrier's own two (0x007731CA..0x00773214,
// the first pair taking the smaller of +0x4 and +0x14 and the second the
// larger). Both tests are read by the mask and the jump together:
// `test ah,0x5` with `jp` is the plain `<`, `test ah,0x41` with `jne` is the
// plain `>`, so a not-a-number bound drops the barrier rather than keeping it.
//
// The distance is the crossing measured from the segment's own start, squared
// and summed in the original's order -- along, then side, then up
// (0x0077321A..0x0077323C) -- and it stays on the register stack at full
// width until `fcom` at 0x00773244 compares it with the best so far. The
// store that follows (`fstp [esp+0x30]` at 0x00773253) is the only place it
// narrows, which is what the volatile slot says.
//
// The four words of the crossing are moved into the record as raw words
// (0x0077324F..0x0077326F), and the winning barrier's first forty bytes with
// `rep movs DWORD` of ten (0x00773290). The flag at +0x51 is nought on entry
// and two on success, and the answer is that flag (0x0077329D `setne`).
bool NFS_THISCALL TakeNearestCrossedBarrier_773170(void* self, void* list,
                                                   const float* segment,
                                                   void* record) {
    At<unsigned char>(record, 0x51) = 0;

    void* found = nullptr;
    float best = 1e38f;  // 0x7E967699 exactly

    for (unsigned char* entry = At<unsigned char*>(list, 0x4);
         entry != At<unsigned char*>(list, 0x8); entry += 0x28) {
        if ((At<unsigned char>(self, 0x0) & At<unsigned char>(entry, 0xd)) !=
            0) {
            continue;
        }

        alignas(4) unsigned char crossing[0x10];
        if (!::nfs::Named<CrossingFn>(&::nfs::math::IntersectSegmentsXZ)(segment, entry, crossing)) {
            continue;
        }

        const float low = At<float>(entry, 0x04) < At<float>(entry, 0x14)
                              ? At<float>(entry, 0x04)
                              : At<float>(entry, 0x14);
        if (!(At<float>(crossing, 0x04) > low)) {
            continue;
        }
        const float high = At<float>(entry, 0x04) > At<float>(entry, 0x14)
                               ? At<float>(entry, 0x04)
                               : At<float>(entry, 0x14);
        if (!(At<float>(crossing, 0x04) < high)) {
            continue;
        }

        const long double up = Wide(At<float>(crossing, 0x08)) - segment[2];
        const long double side = Wide(At<float>(crossing, 0x04)) - segment[1];
        const long double along = Wide(At<float>(crossing, 0x00)) - segment[0];
        const long double reach = along * along + side * side + up * up;
        if (!(reach < best)) {
            continue;
        }

        volatile float slot = reach;
        best = slot;
        ::nfs::StoreWord(record, 0x00, WordAt(crossing, 0x00));
        ::nfs::StoreWord(record, 0x04, WordAt(crossing, 0x04));
        ::nfs::StoreWord(record, 0x08, WordAt(crossing, 0x08));
        ::nfs::StoreWord(record, 0x0c, WordAt(crossing, 0x0c));
        found = entry;
    }

    if (found != nullptr) {
        ::nfs::CopyWords(static_cast<unsigned char*>(record) + 0x20, found,
                         0xa);
        At<unsigned char>(record, 0x51) = 2;
    }

    return At<unsigned char>(record, 0x51) != 0;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x007732b0, nfs::math::TakeNearestCrossedEdge_7732b0);
NFS_DIAGNOSTIC_CODE(0x007732b0, nfs::math::TakeNearestCrossedEdge_7732b0);
NFS_BIND_CODE(0x00773170, nfs::math::TakeNearestCrossedBarrier_773170);
NFS_DIAGNOSTIC_CODE(0x00773170, nfs::math::TakeNearestCrossedBarrier_773170);

#else
#include "game/world/collision/collision_contact.h"
namespace nfs::math {
bool TakeNearestCrossedEdge_7732b0(unsigned char filter,nfs::world::CollisionInstances instances,const float* segment,nfs::world::CollisionContact& contact) {return nfs::world::TakeNearestCrossedEdge(filter,instances,segment,contact);}
bool TakeNearestCrossedBarrier_773170(unsigned char filter,std::span<const nfs::world::CollisionBarrier> barriers,const float* segment,nfs::world::CollisionContact& contact) {return nfs::world::TakeNearestCrossedBarrier(filter,barriers,segment,contact);}
}
#endif
