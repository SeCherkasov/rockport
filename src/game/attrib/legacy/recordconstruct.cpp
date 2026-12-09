#include "game/attrib/collections/shared_surface_storage.h"
#include "game/math/scalar/fixed_point16_scale.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/native_frame_unwind.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep06 {
void NFS_THISCALL CameraAnchor_SetModel(void* self, unsigned key);
}  // namespace nfs::sweep06



// 0x004716A0 -- a constructor. It clears about forty words of its object,
// builds three sub-objects, and then fills eight fields from an attribute
// record, each of them through the same question: does the array hold a value,
// and if not, what is the default for that type.

namespace nfs::attrib {

extern void ReleaseFirstRecordHandleOnUnwind() __asm__(NFS_ASM_CODE(8823296));
extern void ReleaseSecondRecordHandleOnUnwind() __asm__(NFS_ASM_CODE(8823310));
extern void ReleaseThirdRecordHandleOnUnwind() __asm__(NFS_ASM_CODE(8823324));

namespace {
constexpr platform::NativeCleanupStep kRecordCleanupSteps[] = {
    {-1, &ReleaseFirstRecordHandleOnUnwind},
    {0, &ReleaseSecondRecordHandleOnUnwind},
    {1, &ReleaseThirdRecordHandleOnUnwind},
};
constexpr platform::NativeCleanupPlan kRecordCleanupPlan(kRecordCleanupSteps);


template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using MakeFirstFn = void NFS_THISCALL(void* part, unsigned value, int a, int b);
using MakeSecondFn = void NFS_THISCALL(void* part, unsigned key, int a, int b);
using MakeThirdFn = void NFS_THISCALL(void* part, unsigned key, int a, int b);
// 0x00452940 Attrib_ArrayGetCount, 0x006269B0 Attrib_DefaultValuePtr -- the
// database's names.
using FinishFn = void NFS_THISCALL(void* self, unsigned argument);

// The value the record holds, or the default for its type when the array is
// empty. Every one of the eight fields below is read this way.
inline const void* ValueOrDefault(const unsigned char* record, unsigned offset,
                                  int kind) {
    if (reinterpret_cast<const Array*>(record + offset)->Count() != 0) {
        return record + offset + 8;
    }
    return DefaultValuePtr(static_cast<unsigned>(kind));
}


// Degrees as the record keeps them into the sixteen-bit turn the object wants:
// times 65536 (the constant at 0x00893348), truncated toward zero, divided by
// 360. MSVC spelled the divide with the magic 0xB60B60B7, an add and a shift
// of eight, which is signed division truncating toward zero.
inline unsigned short ToTurns(const void* source) {
    const long double scaled = static_cast<long double>(
                                   *static_cast<const float*>(source)) *
                               Global<const float>(::nfs::math::FixedPoint16ScaleAddress());
    return static_cast<unsigned short>(::nfs::math::IntegerConversion::ToInt32(scaled) / 360);
}

}  // namespace

// 0x004716A0. Hands `this` back, so it is not void.
//
// The record every field is read from is at +0x108 and is fetched again before
// each one: 0x00452940 and 0x006269B0 can both move it, and the original asks
// again for that reason.
//
// The three constants pushed into the sub-objects are the original's:
// 0x00988E84 is read for the first, and 0xEEC2271A -- a name hash -- is given
// to both of the others.
void* NFS_THISCALL Construct_4716a0([[maybe_unused]] void* self,
                                    [[maybe_unused]] unsigned argument) {
    // Original subobject states and per-use attribute reads share the native frame.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push -1\n\t"  // 0x004716A0
        "push offset %c[handler]\n\t"  // 0x004716A2
        "mov eax, dword ptr fs:[0]\n\t"  // 0x004716A7
        "push eax\n\t"  // 0x004716AD
        "mov dword ptr fs:[0], esp\n\t"  // 0x004716AE
        "push ecx\n\t"  // 0x004716B5
        "push ebx\n\t"  // 0x004716B6
        "push ebp\n\t"  // 0x004716B7
        "push esi\n\t"  // 0x004716B8
        "push edi\n\t"  // 0x004716B9
        "mov esi, ecx\n\t"  // 0x004716BA
        "mov dword ptr [esp + 0x10], esi\n\t"  // 0x004716BC
        "xor ebx, ebx\n\t"  // 0x004716C0
        "mov dword ptr [esi], ebx\n\t"  // 0x004716C2
        "mov dword ptr [esi + 4], ebx\n\t"  // 0x004716C4
        "mov dword ptr [esi + 8], ebx\n\t"  // 0x004716C7
        "mov dword ptr [esi + 0x10], ebx\n\t"  // 0x004716CA
        "mov dword ptr [esi + 0x14], ebx\n\t"  // 0x004716CD
        "mov dword ptr [esi + 0x20], ebx\n\t"  // 0x004716D0
        "mov dword ptr [esi + 0x24], ebx\n\t"  // 0x004716D3
        "mov dword ptr [esi + 0x28], ebx\n\t"  // 0x004716D6
        "mov dword ptr [esi + 0x30], ebx\n\t"  // 0x004716D9
        "mov dword ptr [esi + 0x34], ebx\n\t"  // 0x004716DC
        "mov dword ptr [esi + 0x38], ebx\n\t"  // 0x004716DF
        "mov dword ptr [esi + 0x40], ebx\n\t"  // 0x004716E2
        "mov dword ptr [esi + 0x44], ebx\n\t"  // 0x004716E5
        "mov dword ptr [esi + 0x48], ebx\n\t"  // 0x004716E8
        "push ebx\n\t"  // 0x004716EB
        "mov dword ptr [esi + 0x90], ebx\n\t"  // 0x004716EC
        "mov dword ptr [esi + 0x94], ebx\n\t"  // 0x004716F2
        "mov eax, dword ptr [" NFS_ASM_AT(sharedSurfaceHandle, +0x4, 0x00988e84) "]\n\t"  // 0x004716F8
        "push ebx\n\t"  // 0x004716FD
        "lea ecx, [esi + 0x98]\n\t"  // 0x004716FE
        "push eax\n\t"  // 0x00471704
        "call " NFS_ASM_CODE(4619312) "\n\t"  // 0x00471705
        "push ebx\n\t"  // 0x0047170A
        "push ebx\n\t"  // 0x0047170B
        "mov ebp, 0x3f800000\n\t"  // 0x0047170C
        "push 0xeec2271a\n\t"  // 0x00471711
        "lea ecx, [esi + 0xec]\n\t"  // 0x00471716
        "mov dword ptr [esp + 0x28], ebx\n\t"  // 0x0047171C
        "mov dword ptr [esi + 0xac], ebx\n\t"  // 0x00471720
        "mov dword ptr [esi + 0xb0], ebx\n\t"  // 0x00471726
        "mov dword ptr [esi + 0xb4], ebx\n\t"  // 0x0047172C
        "mov dword ptr [esi + 0xb8], ebx\n\t"  // 0x00471732
        "mov byte ptr [esi + 0xbc], bl\n\t"  // 0x00471738
        "mov byte ptr [esi + 0xbd], bl\n\t"  // 0x0047173E
        "mov byte ptr [esi + 0xbe], bl\n\t"  // 0x00471744
        "mov byte ptr [esi + 0xbf], bl\n\t"  // 0x0047174A
        "mov byte ptr [esi + 0xc0], bl\n\t"  // 0x00471750
        "mov byte ptr [esi + 0xc1], bl\n\t"  // 0x00471756
        "mov byte ptr [esi + 0xc2], bl\n\t"  // 0x0047175C
        "mov byte ptr [esi + 0xc3], bl\n\t"  // 0x00471762
        "mov dword ptr [esi + 0xc4], ebp\n\t"  // 0x00471768
        "call " NFS_ASM_CODE(4654896) "\n\t"  // 0x0047176E
        "push ebx\n\t"  // 0x00471773
        "push ebx\n\t"  // 0x00471774
        "push 0xeec2271a\n\t"  // 0x00471775
        "lea ecx, [esi + 0x100]\n\t"  // 0x0047177A
        "mov byte ptr [esp + 0x28], 1\n\t"  // 0x00471780
        "call " NFS_ASM_CODE(4655072) "\n\t"  // 0x00471785
        "mov edi, dword ptr [esi + 0x108]\n\t"  // 0x0047178A
        "lea ecx, [edi + 0x50]\n\t"  // 0x00471790
        "mov byte ptr [esp + 0x1c], 2\n\t"  // 0x00471793
        "mov word ptr [esi + 0xc8], 3\n\t"  // 0x00471798
        "call " NFS_ASM_CODE(4532544) "\n\t"  // 0x004717A1
        "test eax, eax\n\t"  // 0x004717A6
        "jbe .Lrecord_ctor_004717af_%=\n\t"  // 0x004717A8
        "lea eax, [edi + 0x58]\n\t"  // 0x004717AA
        "jmp .Lrecord_ctor_004717b9_%=\n\t"  // 0x004717AD
        ".Lrecord_ctor_004717af_%=:\n\t"
        "push 4\n\t"  // 0x004717AF
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x004717B1
        "add esp, 4\n\t"  // 0x004717B6
        ".Lrecord_ctor_004717b9_%=:\n\t"
        "fld dword ptr [eax]\n\t"  // 0x004717B9
        "fmul dword ptr [" NFS_FIXED_POINT16_SCALE_ASM "]\n\t"  // 0x004717BB
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x004717C1
        "mov edi, dword ptr [esi + 0x108]\n\t"  // 0x004717C6
        "mov ecx, eax\n\t"  // 0x004717CC
        "mov eax, 0xb60b60b7\n\t"  // 0x004717CE
        "imul ecx\n\t"  // 0x004717D3
        "add edx, ecx\n\t"  // 0x004717D5
        "sar edx, 8\n\t"  // 0x004717D7
        "mov ecx, edx\n\t"  // 0x004717DA
        "shr ecx, 0x1f\n\t"  // 0x004717DC
        "add ecx, edx\n\t"  // 0x004717DF
        "mov word ptr [esi + 0xca], cx\n\t"  // 0x004717E1
        "lea ecx, [edi + 0x20]\n\t"  // 0x004717E8
        "call " NFS_ASM_CODE(4532544) "\n\t"  // 0x004717EB
        "test eax, eax\n\t"  // 0x004717F0
        "jbe .Lrecord_ctor_004717f9_%=\n\t"  // 0x004717F2
        "lea eax, [edi + 0x28]\n\t"  // 0x004717F4
        "jmp .Lrecord_ctor_00471803_%=\n\t"  // 0x004717F7
        ".Lrecord_ctor_004717f9_%=:\n\t"
        "push 4\n\t"  // 0x004717F9
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x004717FB
        "add esp, 4\n\t"  // 0x00471800
        ".Lrecord_ctor_00471803_%=:\n\t"
        "mov edi, dword ptr [esi + 0x108]\n\t"  // 0x00471803
        "mov edx, dword ptr [eax]\n\t"  // 0x00471809
        "lea ecx, [edi + 0x40]\n\t"  // 0x0047180B
        "mov dword ptr [esi + 0xcc], edx\n\t"  // 0x0047180E
        "call " NFS_ASM_CODE(4532544) "\n\t"  // 0x00471814
        "test eax, eax\n\t"  // 0x00471819
        "jbe .Lrecord_ctor_00471822_%=\n\t"  // 0x0047181B
        "lea eax, [edi + 0x48]\n\t"  // 0x0047181D
        "jmp .Lrecord_ctor_0047182c_%=\n\t"  // 0x00471820
        ".Lrecord_ctor_00471822_%=:\n\t"
        "push 4\n\t"  // 0x00471822
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x00471824
        "add esp, 4\n\t"  // 0x00471829
        ".Lrecord_ctor_0047182c_%=:\n\t"
        "mov edi, dword ptr [esi + 0x108]\n\t"  // 0x0047182C
        "mov eax, dword ptr [eax]\n\t"  // 0x00471832
        "lea ecx, [edi + 0x10]\n\t"  // 0x00471834
        "mov dword ptr [esi + 0xd0], eax\n\t"  // 0x00471837
        "call " NFS_ASM_CODE(4532544) "\n\t"  // 0x0047183D
        "test eax, eax\n\t"  // 0x00471842
        "jbe .Lrecord_ctor_0047184b_%=\n\t"  // 0x00471844
        "lea eax, [edi + 0x18]\n\t"  // 0x00471846
        "jmp .Lrecord_ctor_00471855_%=\n\t"  // 0x00471849
        ".Lrecord_ctor_0047184b_%=:\n\t"
        "push 4\n\t"  // 0x0047184B
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x0047184D
        "add esp, 4\n\t"  // 0x00471852
        ".Lrecord_ctor_00471855_%=:\n\t"
        "mov ecx, dword ptr [eax]\n\t"  // 0x00471855
        "mov edi, dword ptr [esi + 0x108]\n\t"  // 0x00471857
        "mov dword ptr [esi + 0xd4], ecx\n\t"  // 0x0047185D
        "lea ecx, [edi + 0x30]\n\t"  // 0x00471863
        "call " NFS_ASM_CODE(4532544) "\n\t"  // 0x00471866
        "test eax, eax\n\t"  // 0x0047186B
        "jbe .Lrecord_ctor_00471874_%=\n\t"  // 0x0047186D
        "lea eax, [edi + 0x38]\n\t"  // 0x0047186F
        "jmp .Lrecord_ctor_0047187e_%=\n\t"  // 0x00471872
        ".Lrecord_ctor_00471874_%=:\n\t"
        "push 4\n\t"  // 0x00471874
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x00471876
        "add esp, 4\n\t"  // 0x0047187B
        ".Lrecord_ctor_0047187e_%=:\n\t"
        "fld dword ptr [eax]\n\t"  // 0x0047187E
        "fmul dword ptr [" NFS_FIXED_POINT16_SCALE_ASM "]\n\t"  // 0x00471880
        "call " NFS_ASM_TRUNCATE_X87 "\n\t"  // 0x00471886
        "mov edi, dword ptr [esi + 0x108]\n\t"  // 0x0047188B
        "mov ecx, eax\n\t"  // 0x00471891
        "mov eax, 0xb60b60b7\n\t"  // 0x00471893
        "imul ecx\n\t"  // 0x00471898
        "add edx, ecx\n\t"  // 0x0047189A
        "sar edx, 8\n\t"  // 0x0047189C
        "mov eax, edx\n\t"  // 0x0047189F
        "shr eax, 0x1f\n\t"  // 0x004718A1
        "add eax, edx\n\t"  // 0x004718A4
        "lea ecx, [edi + 0x64]\n\t"  // 0x004718A6
        "mov word ptr [esi + 0xd8], ax\n\t"  // 0x004718A9
        "call " NFS_ASM_CODE(4532544) "\n\t"  // 0x004718B0
        "test eax, eax\n\t"  // 0x004718B5
        "jbe .Lrecord_ctor_004718be_%=\n\t"  // 0x004718B7
        "lea eax, [edi + 0x6c]\n\t"  // 0x004718B9
        "jmp .Lrecord_ctor_004718c8_%=\n\t"  // 0x004718BC
        ".Lrecord_ctor_004718be_%=:\n\t"
        "push 1\n\t"  // 0x004718BE
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x004718C0
        "add esp, 4\n\t"  // 0x004718C5
        ".Lrecord_ctor_004718c8_%=:\n\t"
        "movzx cx, byte ptr [eax]\n\t"  // 0x004718C8
        "mov edi, dword ptr [esi + 0x108]\n\t"  // 0x004718CC
        "mov word ptr [esi + 0xe0], cx\n\t"  // 0x004718D2
        "mov ecx, edi\n\t"  // 0x004718D9
        "call " NFS_ASM_CODE(4532544) "\n\t"  // 0x004718DB
        "test eax, eax\n\t"  // 0x004718E0
        "jbe .Lrecord_ctor_004718e9_%=\n\t"  // 0x004718E2
        "lea eax, [edi + 8]\n\t"  // 0x004718E4
        "jmp .Lrecord_ctor_004718f3_%=\n\t"  // 0x004718E7
        ".Lrecord_ctor_004718e9_%=:\n\t"
        "push 4\n\t"  // 0x004718E9
        "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x004718EB
        "add esp, 4\n\t"  // 0x004718F0
        ".Lrecord_ctor_004718f3_%=:\n\t"
        "mov edx, dword ptr [eax]\n\t"  // 0x004718F3
        "mov eax, dword ptr [esp + 0x24]\n\t"  // 0x004718F5
        "push eax\n\t"  // 0x004718F9
        "mov ecx, esi\n\t"  // 0x004718FA
        "mov dword ptr [esi + 0xdc], edx\n\t"  // 0x004718FC
        "call " NFS_ASM_CODE(4658032) "\n\t"  // 0x00471902
        "mov ecx, dword ptr [esp + 0x14]\n\t"  // 0x00471907
        "pop edi\n\t"  // 0x0047190B
        "mov dword ptr [esi + 0x50], ebp\n\t"  // 0x0047190C
        "mov dword ptr [esi + 0x54], ebx\n\t"  // 0x0047190F
        "mov dword ptr [esi + 0x58], ebx\n\t"  // 0x00471912
        "mov dword ptr [esi + 0x5c], ebx\n\t"  // 0x00471915
        "mov dword ptr [esi + 0x60], ebx\n\t"  // 0x00471918
        "mov dword ptr [esi + 0x64], ebp\n\t"  // 0x0047191B
        "mov dword ptr [esi + 0x68], ebx\n\t"  // 0x0047191E
        "mov dword ptr [esi + 0x6c], ebx\n\t"  // 0x00471921
        "mov dword ptr [esi + 0x70], ebx\n\t"  // 0x00471924
        "mov dword ptr [esi + 0x74], ebx\n\t"  // 0x00471927
        "mov dword ptr [esi + 0x78], ebp\n\t"  // 0x0047192A
        "mov dword ptr [esi + 0x7c], ebx\n\t"  // 0x0047192D
        "mov dword ptr [esi + 0x80], ebx\n\t"  // 0x00471930
        "mov dword ptr [esi + 0x84], ebx\n\t"  // 0x00471936
        "mov dword ptr [esi + 0x88], ebx\n\t"  // 0x0047193C
        "mov dword ptr [esi + 0x8c], ebp\n\t"  // 0x00471942
        "mov eax, esi\n\t"  // 0x00471948
        "pop esi\n\t"  // 0x0047194A
        "pop ebp\n\t"  // 0x0047194B
        "pop ebx\n\t"  // 0x0047194C
        "mov dword ptr fs:[0], ecx\n\t"  // 0x0047194D
        "add esp, 0x10\n\t"  // 0x00471954
        "ret 4\n\t"  // 0x00471957
        NFS_ASM_ENTRY(8823296)  // 0x0086A200: original native entry.
        "mov ecx, dword ptr [ebp - 0x10]\n\t"  // 0x0086A200
        "add ecx, 0x98\n\t"  // 0x0086A203
        "jmp " NFS_ASM_CODE(4624560) "\n\t"  // 0x0086A209
        NFS_ASM_ENTRY(8823310)  // 0x0086A20E: original native entry.
        "mov ecx, dword ptr [ebp - 0x10]\n\t"  // 0x0086A20E
        "add ecx, 0xec\n\t"  // 0x0086A211
        "jmp " NFS_ASM_CODE(4619584) "\n\t"  // 0x0086A217
        NFS_ASM_ENTRY(8823324)  // 0x0086A21C: original native entry.
        "mov ecx, dword ptr [ebp - 0x10]\n\t"  // 0x0086A21C
        "add ecx, 0x100\n\t"  // 0x0086A21F
        "jmp " NFS_ASM_CODE(4619856) "\n\t"  // 0x0086A225
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kRecordCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004716a0, nfs::attrib::Construct_4716a0);
NFS_DIAGNOSTIC_CODE(0x004716a0, nfs::attrib::Construct_4716a0);
