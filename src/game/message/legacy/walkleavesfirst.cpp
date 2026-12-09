#include "game/attrib/collections/ugroup_visitor.h"
#include "game/attrib/collections/ugroup.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/message/original_data/objects.h"
#include "platform/native_frame_unwind.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL EraseFirst_5ceef0(void* self, unsigned char* first, unsigned char* last);
void NFS_THISCALL EraseSecond_5cf3f0(void* self, unsigned char* first, unsigned char* last);
void* NFS_THISCALL AdvanceReference_5d0df0(void* self, void* container);
}  // namespace nfs::attrib
namespace nfs::memory {
void HeapFree(void* block);
}  // namespace nfs::memory
namespace nfs::message {
void InitResolvers_5d79b0();
}  // namespace nfs::message
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::message {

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

// Start of a node's 16-byte records: +0xC, taken as a record count from
// the node itself when bit 1 of +0x4 is set.
inline unsigned char* Records_5cf6b0(unsigned char* node) {
    unsigned char* base = At<unsigned char*>(node, 0xc);
    if ((At<unsigned>(node, 0x4) & 0x2u) != 0) {
        base = node + reinterpret_cast<unsigned>(base) * 0x10u;
    }
    return base;
}

// 0x5D1F90, 139 bytes. Destroys a record node that owns its record array
// (bit 2 of +0x4, array at +0xC): the leaf records are erased first
// (0x5CF3F0), then the child records (0x5CEEF0), each range recomputed
// from the node, and the array itself goes back to the heap (Heap_Free
// 0x4655F0) by the raw +0xC word. Thiscall, plain ret.
void NFS_THISCALL DestroyNode_5d1f90(void* self) {
    using EraseFn = void NFS_THISCALL(void*, unsigned char*, unsigned char*);
    using FreeFn = void(void*);
    unsigned char* const node = static_cast<unsigned char*>(self);
    if ((At<unsigned>(node, 0x4) & 0x4u) == 0 ||
        At<unsigned char*>(node, 0xc) == nullptr) {
        return;
    }
    unsigned char* base = Records_5cf6b0(node);
    unsigned children = At<unsigned>(node, 0x4) >> 5;
    ::nfs::Named<EraseFn>(&::nfs::attrib::EraseSecond_5cf3f0)(
        self, base + children * 0x10u,
        base + (At<unsigned>(node, 0x8) + children) * 0x10u);
    base = Records_5cf6b0(node);
    children = At<unsigned>(node, 0x4) >> 5;
    ::nfs::Named<EraseFn>(&::nfs::attrib::EraseFirst_5ceef0)(self, base, base + children * 0x10u);
    ::nfs::Named<FreeFn>(&::nfs::memory::HeapFree)(At<void*>(node, 0xc));
}

// The payload of a resolver's descriptor: +0xC, made absolute from the
// descriptor when bit 1 of its +0x4 byte is set.
inline unsigned char* Payload_5d2ff0(unsigned char* descriptor) {
    unsigned char* payload = At<unsigned char*>(descriptor, 0xc);
    if ((At<unsigned char>(descriptor, 0x4) & 0x2u) != 0) {
        payload = descriptor + reinterpret_cast<unsigned>(payload);
    }
    return payload;
}

// 0x5D2FF0, 132 bytes. Resolver for tag 'eS  ': payload +8 is the count,
// and the reference words follow the count words at +C. Keep the native
// registration and state around each reached AdvanceReference call; the
// computed-address null gate and per-step count reread remain. cdecl, bare ret.
void ResolveReferences_5d2ff0([[maybe_unused]] unsigned char* descriptor,
                                  [[maybe_unused]] void* container) {
    // Native state and cleanup retain the current computed-address null gate.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR fs:[0]\n\t"  // 0x005D2FF0
        "push 0xffffffff\n\t"  // 0x005D2FF6
        "push offset " NFS_ASM_CODE(8866023) "\n\t"  // 0x005D2FF8
        "push eax\n\t"  // 0x005D2FFD
        "mov eax,DWORD PTR [esp+0x10]\n\t"  // 0x005D2FFE
        "mov DWORD PTR fs:[0],esp\n\t"  // 0x005D3002
        "mov cl,BYTE PTR [eax+0x4]\n\t"  // 0x005D3009
        "sub esp,0x8\n\t"  // 0x005D300C
        "test cl,0x2\n\t"  // 0x005D300F
        "push ebx\n\t"  // 0x005D3012
        "push esi\n\t"  // 0x005D3013
        "push edi\n\t"  // 0x005D3014
        "mov edi,DWORD PTR [eax+0xc]\n\t"  // 0x005D3015
        "je .Lresolve_native_005d2ff0_005d301c_%=\n\t"  // 0x005D3018
        "add edi,eax\n\t"  // 0x005D301A
        ".Lresolve_native_005d2ff0_005d301c_%=:\n\t"
        "mov eax,DWORD PTR [edi+0x8]\n\t"  // 0x005D301C
        "xor esi,esi\n\t"  // 0x005D301F
        "test eax,eax\n\t"  // 0x005D3021
        "lea ebx,[edi+eax*4+0xc]\n\t"  // 0x005D3023
        "mov DWORD PTR [esp+0xc],ebx\n\t"  // 0x005D3027
        "mov DWORD PTR [esp+0x24],esi\n\t"  // 0x005D302B
        "jbe .Lresolve_native_005d2ff0_005d3062_%=\n\t"  // 0x005D302F
        ".Lresolve_native_005d2ff0_005d3031_%=:\n\t"
        "lea ecx,[ebx+esi*4]\n\t"  // 0x005D3031
        "mov DWORD PTR [esp+0x10],ecx\n\t"  // 0x005D3034
        "test ecx,ecx\n\t"  // 0x005D3038
        "mov DWORD PTR [esp+0x1c],0x0\n\t"  // 0x005D303A
        "je .Lresolve_native_005d2ff0_005d304e_%=\n\t"  // 0x005D3042
        "mov eax,DWORD PTR [esp+0x28]\n\t"  // 0x005D3044
        "push eax\n\t"  // 0x005D3048
        "call " NFS_ASM_CODE(6098416) "\n\t"  // 0x005D3049
        ".Lresolve_native_005d2ff0_005d304e_%=:\n\t"
        "mov eax,DWORD PTR [edi+0x8]\n\t"  // 0x005D304E
        "inc esi\n\t"  // 0x005D3051
        "cmp esi,eax\n\t"  // 0x005D3052
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"  // 0x005D3054
        "mov DWORD PTR [esp+0x24],esi\n\t"  // 0x005D305C
        "jb .Lresolve_native_005d2ff0_005d3031_%=\n\t"  // 0x005D3060
        ".Lresolve_native_005d2ff0_005d3062_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"  // 0x005D3062
        "pop edi\n\t"  // 0x005D3066
        "pop esi\n\t"  // 0x005D3067
        "pop ebx\n\t"  // 0x005D3068
        "mov DWORD PTR fs:[0],ecx\n\t"  // 0x005D3069
        "add esp,0x14\n\t"  // 0x005D3070
        "ret\n\t"  // 0x005D3073
        NFS_ASM_ENTRY(8866000)  // 0x008748D0: original unwind action.
        "mov eax, dword ptr [ebp + 4]\n\t"  // 0x008748D0
        "mov ecx, dword ptr [ebp - 0x14]\n\t"  // 0x008748D3
        "lea edx, [ecx + eax*4]\n\t"  // 0x008748D6
        "push edx\n\t"  // 0x008748D9
        "mov eax, dword ptr [ebp - 0x10]\n\t"  // 0x008748DA
        "push eax\n\t"  // 0x008748DD
        "call " NFS_ASM_CODE(4198496) "\n\t"  // 0x008748DE
        "add esp, 8\n\t"  // 0x008748E3
        "ret\n\t"  // 0x008748E6
        NFS_ASM_ENTRY(8866023)  // 0x008748E7: original C++ frame handler.
        "mov eax,offset " NFS_ASM_AT(rdata_008D6B30, +0x8, 0x008d6b38) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x5D3130, 142 bytes. Resolver for tag 'eA  ': entry count is the raw
// wrapping sum at payload +8 and +4, with reference words after the entries
// at +10. The native state and computed-address gate match 0x5D2FF0.
// cdecl, bare ret.
void ResolveReferencePairs_5d3130([[maybe_unused]] unsigned char* descriptor,
                                  [[maybe_unused]] void* container) {
    // Native state and cleanup retain the current computed-address null gate.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR fs:[0]\n\t"  // 0x005D3130
        "push 0xffffffff\n\t"  // 0x005D3136
        "push offset " NFS_ASM_CODE(8866135) "\n\t"  // 0x005D3138
        "push eax\n\t"  // 0x005D313D
        "mov eax,DWORD PTR [esp+0x10]\n\t"  // 0x005D313E
        "mov DWORD PTR fs:[0],esp\n\t"  // 0x005D3142
        "mov cl,BYTE PTR [eax+0x4]\n\t"  // 0x005D3149
        "sub esp,0x8\n\t"  // 0x005D314C
        "test cl,0x2\n\t"  // 0x005D314F
        "push ebx\n\t"  // 0x005D3152
        "push esi\n\t"  // 0x005D3153
        "mov esi,DWORD PTR [eax+0xc]\n\t"  // 0x005D3154
        "push edi\n\t"  // 0x005D3157
        "je .Lresolve_native_005d3130_005d315c_%=\n\t"  // 0x005D3158
        "add esi,eax\n\t"  // 0x005D315A
        ".Lresolve_native_005d3130_005d315c_%=:\n\t"
        "mov eax,DWORD PTR [esi+0x8]\n\t"  // 0x005D315C
        "mov ecx,DWORD PTR [esi+0x4]\n\t"  // 0x005D315F
        "add eax,ecx\n\t"  // 0x005D3162
        "xor edi,edi\n\t"  // 0x005D3164
        "test eax,eax\n\t"  // 0x005D3166
        "lea ebx,[esi+eax*4+0x10]\n\t"  // 0x005D3168
        "mov DWORD PTR [esp+0xc],ebx\n\t"  // 0x005D316C
        "mov DWORD PTR [esp+0x24],edi\n\t"  // 0x005D3170
        "jbe .Lresolve_native_005d3130_005d31ac_%=\n\t"  // 0x005D3174
        ".Lresolve_native_005d3130_005d3176_%=:\n\t"
        "lea ecx,[ebx+edi*4]\n\t"  // 0x005D3176
        "mov DWORD PTR [esp+0x10],ecx\n\t"  // 0x005D3179
        "test ecx,ecx\n\t"  // 0x005D317D
        "mov DWORD PTR [esp+0x1c],0x0\n\t"  // 0x005D317F
        "je .Lresolve_native_005d3130_005d3193_%=\n\t"  // 0x005D3187
        "mov edx,DWORD PTR [esp+0x28]\n\t"  // 0x005D3189
        "push edx\n\t"  // 0x005D318D
        "call " NFS_ASM_CODE(6098416) "\n\t"  // 0x005D318E
        ".Lresolve_native_005d3130_005d3193_%=:\n\t"
        "mov eax,DWORD PTR [esi+0x8]\n\t"  // 0x005D3193
        "mov edx,DWORD PTR [esi+0x4]\n\t"  // 0x005D3196
        "inc edi\n\t"  // 0x005D3199
        "add eax,edx\n\t"  // 0x005D319A
        "cmp edi,eax\n\t"  // 0x005D319C
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"  // 0x005D319E
        "mov DWORD PTR [esp+0x24],edi\n\t"  // 0x005D31A6
        "jb .Lresolve_native_005d3130_005d3176_%=\n\t"  // 0x005D31AA
        ".Lresolve_native_005d3130_005d31ac_%=:\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"  // 0x005D31AC
        "pop edi\n\t"  // 0x005D31B0
        "pop esi\n\t"  // 0x005D31B1
        "pop ebx\n\t"  // 0x005D31B2
        "mov DWORD PTR fs:[0],ecx\n\t"  // 0x005D31B3
        "add esp,0x14\n\t"  // 0x005D31BA
        "ret\n\t"  // 0x005D31BD
        NFS_ASM_ENTRY(8866112)  // 0x00874940: original unwind action.
        "mov eax, dword ptr [ebp + 4]\n\t"  // 0x00874940
        "mov ecx, dword ptr [ebp - 0x14]\n\t"  // 0x00874943
        "lea edx, [ecx + eax*4]\n\t"  // 0x00874946
        "push edx\n\t"  // 0x00874949
        "mov eax, dword ptr [ebp - 0x10]\n\t"  // 0x0087494A
        "push eax\n\t"  // 0x0087494D
        "call " NFS_ASM_CODE(4198496) "\n\t"  // 0x0087494E
        "add esp, 8\n\t"  // 0x00874953
        "ret\n\t"  // 0x00874956
        NFS_ASM_ENTRY(8866135)  // 0x00874957: original C++ frame handler.
        "mov eax,offset " NFS_ASM_AT(rdata_008D6B80, +0x8, 0x008d6b88) "\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x5D31C0, 123 bytes. Resolver for tag 'ic  ': descriptor +8 is reread
// after each computed reference slot at entry +1C. Keep the native FS/state
// frame, true first-formal entry publication and computed-address null gate.
// cdecl, bare ret.
void ResolveEntries_5d31c0([[maybe_unused]] unsigned char* descriptor,
                         [[maybe_unused]] void* container) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"  // 0x005D31C0
        "push offset " NFS_ASM_CODE(8866180) "\n\t"  // 0x005D31C2
        "mov eax, dword ptr fs:[0]\n\t"  // 0x005D31C7
        "push eax\n\t"  // 0x005D31CD
        "mov dword ptr fs:[0], esp\n\t"  // 0x005D31CE
        "push ecx\n\t"  // 0x005D31D5
        "push ebx\n\t"  // 0x005D31D6
        "mov ebx, dword ptr [esp + 0x18]\n\t"  // 0x005D31D7
        "test byte ptr [ebx + 4], 2\n\t"  // 0x005D31DB
        "push esi\n\t"  // 0x005D31DF
        "push edi\n\t"  // 0x005D31E0
        "mov edi, dword ptr [ebx + 0xc]\n\t"  // 0x005D31E1
        "je .Lresolveentries_005d31e8_%=\n\t"  // 0x005D31E4
        "add edi, ebx\n\t"  // 0x005D31E6
        ".Lresolveentries_005d31e8_%=:\n\t"
        "mov eax, dword ptr [ebx + 8]\n\t"  // 0x005D31E8
        "xor esi, esi\n\t"  // 0x005D31EB
        "test eax, eax\n\t"  // 0x005D31ED
        "mov dword ptr [esp + 0x20], edi\n\t"  // 0x005D31EF
        "jbe .Lresolveentries_005d3229_%=\n\t"  // 0x005D31F3
        ".Lresolveentries_005d31f5_%=:\n\t"
        "lea ecx, [edi + 0x1c]\n\t"  // 0x005D31F5
        "mov dword ptr [esp + 0xc], ecx\n\t"  // 0x005D31F8
        "test ecx, ecx\n\t"  // 0x005D31FC
        "mov dword ptr [esp + 0x18], 0\n\t"  // 0x005D31FE
        "je .Lresolveentries_005d3212_%=\n\t"  // 0x005D3206
        "mov eax, dword ptr [esp + 0x24]\n\t"  // 0x005D3208
        "push eax\n\t"  // 0x005D320C
        "call " NFS_ASM_CODE(6098416) "\n\t"  // 0x005D320D
        ".Lresolveentries_005d3212_%=:\n\t"
        "mov eax, dword ptr [ebx + 8]\n\t"  // 0x005D3212
        "inc esi\n\t"  // 0x005D3215
        "add edi, 0x40\n\t"  // 0x005D3216
        "cmp esi, eax\n\t"  // 0x005D3219
        "mov dword ptr [esp + 0x18], 0xffffffff\n\t"  // 0x005D321B
        "mov dword ptr [esp + 0x20], edi\n\t"  // 0x005D3223
        "jb .Lresolveentries_005d31f5_%=\n\t"  // 0x005D3227
        ".Lresolveentries_005d3229_%=:\n\t"
        "mov ecx, dword ptr [esp + 0x10]\n\t"  // 0x005D3229
        "pop edi\n\t"  // 0x005D322D
        "pop esi\n\t"  // 0x005D322E
        "pop ebx\n\t"  // 0x005D322F
        "mov dword ptr fs:[0], ecx\n\t"  // 0x005D3230
        "add esp, 0x10\n\t"  // 0x005D3237
        "ret\n\t"  // 0x005D323A
        NFS_ASM_ENTRY(8866160)  // 0x00874970: original unwind action.
        "mov eax, dword ptr [ebp + 4]\n\t"  // 0x00874970
        "add eax, 0x1c\n\t"  // 0x00874973
        "push eax\n\t"  // 0x00874976
        "mov ecx, dword ptr [ebp - 0x10]\n\t"  // 0x00874977
        "push ecx\n\t"  // 0x0087497A
        "call " NFS_ASM_CODE(4198496) "\n\t"  // 0x0087497B
        "add esp, 8\n\t"  // 0x00874980
        "ret\n\t"  // 0x00874983
        NFS_ASM_ENTRY(8866180)  // 0x00874984: original native handler.
        "mov eax,offset " NFS_ASM_AT(rdata_008D6BA4, +0x8, 0x008d6bac) "\n\t"  // 0x00874984
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"  // 0x00874989
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x5D5AA0, 107 bytes. Cdecl with (container, descriptor), bare ret.
// LowerBound uses the true incoming descriptor slot as its output. Keep the
// original descriptor cached separately for the selected cdecl resolver call.
void Resolve_5d5aa0([[maybe_unused]] void* container,
                   [[maybe_unused]] unsigned char* descriptor) {
    // The true E+8 output alias requires this existing frame boundary.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "sub esp,0x8\n\t"  // 0x005D5AA0
        "push ebx\n\t"  // 0x005D5AA3
        "mov ebx,DWORD PTR [esp+0x14]\n\t"  // 0x005D5AA4
        "test BYTE PTR [ebx+0x4],0x1\n\t"  // 0x005D5AA8
        "push esi\n\t"  // 0x005D5AAC
        "mov esi,DWORD PTR [ebx]\n\t"  // 0x005D5AAD
        "je .Lresolve_dispatch_005d5abd_%=\n\t"  // 0x005D5AAF
        "and esi,0xffff2020\n\t"  // 0x005D5AB1
        "or esi,0x2020\n\t"  // 0x005D5AB7
        ".Lresolve_dispatch_005d5abd_%=:\n\t"
        "mov ecx,DWORD PTR [" NFS_ASM_AT(bss_0091DDC0, +0x0, 0x0091ddc0) "+0x4]\n\t"  // 0x005D5ABD
        "push edi\n\t"  // 0x005D5AC3
        "mov edi,DWORD PTR [" NFS_ASM_AT(bss_0091DDC0, +0x0, 0x0091ddc0) "+0x8]\n\t"  // 0x005D5AC4
        "push 0x0\n\t"  // 0x005D5ACA
        "lea eax,[esp+0x10]\n\t"  // 0x005D5ACC
        "push eax\n\t"  // 0x005D5AD0
        "push edi\n\t"  // 0x005D5AD1
        "push ecx\n\t"  // 0x005D5AD2
        "lea edx,[esp+0x2c]\n\t"  // 0x005D5AD3
        "push edx\n\t"  // 0x005D5AD7
        "mov DWORD PTR [esp+0x20],esi\n\t"  // 0x005D5AD8
        "mov DWORD PTR [esp+0x24],0x0\n\t"  // 0x005D5ADC
        "call " NFS_ASM_CODE(6113856) "\n\t"  // 0x005D5AE4
        "mov eax,DWORD PTR [esp+0x30]\n\t"  // 0x005D5AE9
        "add esp,0x14\n\t"  // 0x005D5AED
        "cmp eax,edi\n\t"  // 0x005D5AF0
        "pop edi\n\t"  // 0x005D5AF2
        "je .Lresolve_dispatch_005d5b05_%=\n\t"  // 0x005D5AF3
        "cmp DWORD PTR [eax],esi\n\t"  // 0x005D5AF5
        "jne .Lresolve_dispatch_005d5b05_%=\n\t"  // 0x005D5AF7
        "mov ecx,DWORD PTR [esp+0x14]\n\t"  // 0x005D5AF9
        "push ecx\n\t"  // 0x005D5AFD
        "push ebx\n\t"  // 0x005D5AFE
        "call DWORD PTR [eax+0x4]\n\t"  // 0x005D5AFF
        "add esp,0x8\n\t"  // 0x005D5B02
        ".Lresolve_dispatch_005d5b05_%=:\n\t"
        "pop esi\n\t"  // 0x005D5B05
        "pop ebx\n\t"  // 0x005D5B06
        "add esp,0x8\n\t"  // 0x005D5B07
        "ret\n\t"  // 0x005D5B0A
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x5D7AD0, 132 bytes. Resolves a loaded record tree in place: the
// resolver table is built on first use (0x5D79B0 while [0x0091DD89] is 0),
// a local visitor (vtable 0x008A34C4, both stop bytes clear, `container`
// at +0x8) walks the tree leaves first (0x5CF530), and the answer is the
// word at +0x7C of the payload of the node's 'Sect' leaf (0x5CF0D0), or 0
// when there is none. cdecl, plain ret.
unsigned ResolveTree_5d7ad0(void* node, void* container) {
    using InitFn = void();
    using LocateFn = unsigned char* NFS_THISCALL(void*, unsigned);
    if (NFS_OBJ(bss_0091DD89) == 0) {
        ::nfs::Named<InitFn>(&::nfs::message::InitResolvers_5d79b0)();
    }
    unsigned visitor[3];
    At<unsigned char>(visitor, 0x4) = 0;
    At<unsigned char>(visitor, 0x5) = 0;
    visitor[0] = NFS_AT(rdata_008A34C0, __builtin_offsetof(::nfs::copy::Rdata_008A34C0, field_04));
    visitor[2] = reinterpret_cast<unsigned>(container);
    attrib::UGroup::WalkLeavesFirst(static_cast<attrib::UGroup*>(node),
        reinterpret_cast<attrib::UGroupVisitor*>(visitor));
    unsigned char* const leaf =
        reinterpret_cast<unsigned char*>(reinterpret_cast<::nfs::attrib::UGroup*>(node)->LocateSecond(0x53656374u));
    unsigned char* const tree = static_cast<unsigned char*>(node);
    const unsigned flags = At<unsigned>(tree, 0x4);
    unsigned char* const end = Records_5cf6b0(tree) +
                               ((flags >> 5) + At<unsigned>(tree, 0x8)) * 0x10u;
    if (leaf == end) {
        return 0;
    }
    return At<unsigned>(Payload_5d2ff0(leaf), 0x7c);
}

}  // namespace nfs::message

NFS_BIND_CODE(0x005d1f90, nfs::message::DestroyNode_5d1f90);
NFS_DIAGNOSTIC_CODE(0x005d1f90, nfs::message::DestroyNode_5d1f90);
NFS_BIND_CODE(0x005d2ff0, nfs::message::ResolveReferences_5d2ff0);
NFS_DIAGNOSTIC_CODE(0x005d2ff0, nfs::message::ResolveReferences_5d2ff0);
NFS_BIND_CODE(0x005d3130, nfs::message::ResolveReferencePairs_5d3130);
NFS_DIAGNOSTIC_CODE(0x005d3130, nfs::message::ResolveReferencePairs_5d3130);
NFS_BIND_CODE(0x005d31c0, nfs::message::ResolveEntries_5d31c0);
NFS_DIAGNOSTIC_CODE(0x005d31c0, nfs::message::ResolveEntries_5d31c0);
NFS_BIND_CODE(0x005d5aa0, nfs::message::Resolve_5d5aa0);
NFS_DIAGNOSTIC_CODE(0x005d5aa0, nfs::message::Resolve_5d5aa0);
NFS_BIND_CODE(0x005d7ad0, nfs::message::ResolveTree_5d7ad0);
NFS_DIAGNOSTIC_CODE(0x005d7ad0, nfs::message::ResolveTree_5d7ad0);
