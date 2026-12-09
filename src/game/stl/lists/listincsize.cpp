#include "core/hook.h"
#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exceptions/cxx_exception_record.h"
#include "game/runtime/exceptions/exception_object.h"
#include "game/string/game_string_entries.h"
#include "platform/native_frame_unwind.h"

// The shared unsigned size update lives in NodeList. This entry retains its
// separate native length-error frame and original physical reply.

namespace nfs::containers {
namespace {

// The original unwind action receives EBP from the frame dispatcher.
__attribute__((naked, noipa)) void ClearMembershipGrowthMessage() {
    asm volatile(
        NFS_ASM_ENTRY(8825920)  // 0x0086AC40
        "leal -0x50(%%ebp),%%ecx\n\t"
        "jmp " NFS_CLEAR_GAME_STRING_SYMBOL
        ::: "memory");
}

constexpr platform::NativeCleanupStep kMembershipGrowthUnwind[] = {
    {-1, &ClearMembershipGrowthMessage},
};

struct MembershipGrowthFunctionInfo {
    platform::NativeCleanupPlan unwind;
    unsigned tryBlockCount;
    const void* tryBlockMap;
    unsigned ipMapCount;
    const void* ipMap;
};
static_assert(sizeof(MembershipGrowthFunctionInfo) == 28);
static_assert(offsetof(MembershipGrowthFunctionInfo, tryBlockCount) == 12);

constexpr MembershipGrowthFunctionInfo kMembershipGrowthInfo{
    platform::NativeCleanupPlan{kMembershipGrowthUnwind}, 0, nullptr, 0, nullptr,
};

__attribute__((naked, noipa)) void DispatchMembershipGrowthException() {
    asm volatile(
        NFS_ASM_ENTRY(8825928)  // 0x0086AC48
        "movl $%c[info],%%eax\n\t"
        "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL
        :: [info] "i"(&kMembershipGrowthInfo) : "memory");
}

}  // namespace

// 0x00485A60: keep the native registration, temporary string and state cell.
// The successful path returns the updated DWORD in EAX and pops one word.
__attribute__((naked, noipa))
unsigned NFS_THISCALL NodeList::GrowMembershipSize(NodeList*, unsigned) {
    asm volatile(
        "movl %%fs:0,%%eax\n\t"
        "movl 4(%%esp),%%edx\n\t"
        "pushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $%c[handler]\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl %%esp,%%fs:0\n\t"
        "movl 8(%%ecx),%%eax\n\t"
        "subl $0x44,%%esp\n\t.cfi_adjust_cfa_offset 0x44\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0x3fffffff,%%esi\n\t"
        "subl %%eax,%%esi\n\t"
        "cmpl %%edx,%%esi\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t"
        "jae 1f\n\t"
        "pushl $0x10\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(rdata_008928F8, +0x0, 0x008928f8) "\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "leal 8(%%esp),%%ecx\n\t"
        "movl $0xf,0x20(%%esp)\n\t"
        "movl $0,0x1c(%%esp)\n\t"
        "movb $0,0xc(%%esp)\n\t"
        "call " NFS_ASSIGN_GAME_STRING_CHARS_SYMBOL "\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "leal (%%esp),%%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 0x20(%%esp),%%ecx\n\t"
        "movl $0,0x50(%%esp)\n\t"
        "call " NFS_CONSTRUCT_LOGIC_ERROR_SYMBOL "\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "pushl $" NFS_ASM_AT(rdata_008C9C44, +0x64, 0x008c9ca8) "\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "leal 0x20(%%esp),%%ecx\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $" NFS_ASM_AT(rdata_008BF27C, +0x14, 0x008bf290) ",0x24(%%esp)\n\t"
        "call " NFS_RAISE_CXX_EXCEPTION_SYMBOL "\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "1: addl %%edx,%%eax\n\t"
        "movl %%eax,8(%%ecx)\n\t"
        "movl 0x44(%%esp),%%ecx\n\t"
        "movl %%ecx,%%fs:0\n\t"
        "addl $0x50,%%esp\n\t.cfi_adjust_cfa_offset -0x50\n\t"
        "ret $4"
        :: [handler] "i"(&DispatchMembershipGrowthException) : "cc", "memory");
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x00485a60, nfs::containers::NodeList::GrowMembershipSize);
NFS_DIAGNOSTIC_CODE(0x00485a60, nfs::containers::NodeList::GrowMembershipSize);

namespace nfs::stl {

// 0x00682140: THIS/one readonly DWORD, RET4, native length-error path.
// Keep the original unsigned (0x3fffffff - size) comparison, full normal EAX,
// FS/state frame and temporary-string cleanup. No shared-family ABI claim.
void NFS_THISCALL ListIncsize_682140([[maybe_unused]] void* self,
                                   [[maybe_unused]] unsigned count) {
    asm volatile(
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"  // mov    eax,fs:0x0
        ".byte 0x8b,0x54,0x24,0x04\n\t"  // mov    edx,DWORD PTR [esp+0x4]
        ".byte 0x6a,0xff\n\t"  // push   0xffffffff
        ".byte 0x68\n\t"  // push   0x87b648
        ".long " NFS_ASM_CODE(8894024) "\n\t"
        ".byte 0x50\n\t"  // push   eax
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"  // mov    DWORD PTR fs:0x0,esp
        ".byte 0x8b,0x41,0x08\n\t"  // mov    eax,DWORD PTR [ecx+0x8]
        ".byte 0x83,0xec,0x44\n\t"  // sub    esp,0x44
        ".byte 0x56\n\t"  // push   esi
        ".byte 0xbe,0xff,0xff,0xff,0x3f\n\t"  // mov    esi,0x3fffffff
        ".byte 0x2b,0xf0\n\t"  // sub    esi,eax
        ".byte 0x3b,0xf2\n\t"  // cmp    esi,edx
        ".byte 0x5e\n\t"  // pop    esi
        ".byte 0x73,0x51\n\t"  // jae    0x6821bd
        ".byte 0x6a,0x10\n\t"  // push   0x10
        ".byte 0x68\n\t"  // push   0x8928f8
        ".long " NFS_ASM_AT(rdata_008928F8, +0x0, 0x008928f8) "\n\t"
        ".byte 0x8d,0x4c,0x24,0x08\n\t"  // lea    ecx,[esp+0x8]
        ".byte 0xc7,0x44,0x24,0x20,0x0f,0x00,0x00,0x00\n\t"  // mov    DWORD PTR [esp+0x20],0xf
        ".byte 0xc7,0x44,0x24,0x1c,0x00,0x00,0x00,0x00\n\t"  // mov    DWORD PTR [esp+0x1c],0x0
        ".byte 0xc6,0x44,0x24,0x0c,0x00\n\t"  // mov    BYTE PTR [esp+0xc],0x0
        ".byte 0xe8\n\t"  // call   0x4303b0
        ".long " NFS_ASSIGN_GAME_STRING_CHARS_SYMBOL " - . - 4\n\t"
        ".byte 0x8d,0x04,0x24\n\t"  // lea    eax,[esp]
        ".byte 0x50\n\t"  // push   eax
        ".byte 0x8d,0x4c,0x24,0x20\n\t"  // lea    ecx,[esp+0x20]
        ".byte 0xc7,0x44,0x24,0x50,0x00,0x00,0x00,0x00\n\t"  // mov    DWORD PTR [esp+0x50],0x0
        ".byte 0xe8\n\t"  // call   0x432d50
        ".long " NFS_CONSTRUCT_LOGIC_ERROR_SYMBOL " - . - 4\n\t"
        ".byte 0x68\n\t"  // push   0x8c9ca8
        ".long " NFS_ASM_AT(rdata_008C9C44, +0x64, 0x008c9ca8) "\n\t"
        ".byte 0x8d,0x4c,0x24,0x20\n\t"  // lea    ecx,[esp+0x20]
        ".byte 0x51\n\t"  // push   ecx
        ".byte 0xc7,0x44,0x24,0x24\n\t"  // mov    DWORD PTR [esp+0x24],0x8bf290
        ".long " NFS_ASM_AT(rdata_008BF27C, +0x14, 0x008bf290) "\n\t"
        ".byte 0xe8\n\t"  // call   0x7c56b0
        ".long " NFS_RAISE_CXX_EXCEPTION_SYMBOL " - . - 4\n\t"
        ".byte 0x03,0xc2\n\t"  // add    eax,edx
        ".byte 0x89,0x41,0x08\n\t"  // mov    DWORD PTR [ecx+0x8],eax
        ".byte 0x8b,0x4c,0x24,0x44\n\t"  // mov    ecx,DWORD PTR [esp+0x44]
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"  // mov    DWORD PTR fs:0x0,ecx
        ".byte 0x83,0xc4,0x50\n\t"  // add    esp,0x50
        ".byte 0xc2,0x04,0x00\n\t"  // ret    0x4
        NFS_ASM_ENTRY(8894016)  // 0x87b640: original embedded entry.
        ".byte 0x8d,0x4d,0xb0\n\t"  // lea    ecx,[ebp-0x50]
        ".byte 0xe9\n\t"  // jmp    0x42c850
        ".long " NFS_CLEAR_GAME_STRING_SYMBOL " - . - 4\n\t"
        NFS_ASM_ENTRY(8894024)  // 0x87b648: original embedded entry.
        ".byte 0xb8\n\t"  // mov    eax,0x8ded20
        ".long " NFS_ASM_AT(rdata_008DED20, +0x0, 0x008ded20) "\n\t"
        ".byte 0xe9\n\t"  // jmp    0x7c4cd0
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
        : : : "eax", "ecx", "edx", "cc", "memory",
              "st", "st(1)", "st(2)", "st(3)",
              "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x00682140, nfs::stl::ListIncsize_682140);
NFS_DIAGNOSTIC_CODE(0x00682140, nfs::stl::ListIncsize_682140);
