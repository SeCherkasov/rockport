#include "core/hook.h"
#include "core/original.h"
#include "platform/native_frame_unwind.h"

namespace nfs::message {
namespace {
using ReleaseFn = void NFS_THISCALL(void*, unsigned);

// The unwind walker supplies the owning frame in EBP. The two subobject
// layouts share the same cleanup contract, with the original +4/+8 offsets.
__attribute__((naked, noipa)) void ReleaseSubobjectAt4OnUnwind() {
    asm volatile(
        "movl 4(%ebp), %eax\n\t"
        "addl $4, %eax\n\t"
        "pushl %eax\n\t"
        "movl -0x10(%ebp), %ecx\n\t"
        "pushl %ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "addl $8, %esp\n\t"
        "ret");
}

__attribute__((naked, noipa)) void ReleaseSubobjectAt8OnUnwind() {
    asm volatile(
        "movl 4(%ebp), %eax\n\t"
        "addl $8, %eax\n\t"
        "pushl %eax\n\t"
        "movl -0x10(%ebp), %ecx\n\t"
        "pushl %ecx\n\t"
        "call " NFS_ASM_CODE(4198496) "\n\t"
        "addl $8, %esp\n\t"
        "ret");
}

constexpr platform::NativeCleanupStep kReleaseAt4Steps[] = {
    {-1, &ReleaseSubobjectAt4OnUnwind},
};
constexpr platform::NativeCleanupStep kReleaseAt8Steps[] = {
    {-1, &ReleaseSubobjectAt8OnUnwind},
};
constexpr platform::NativeCleanupPlan kReleaseAt4Plan(kReleaseAt4Steps);
constexpr platform::NativeCleanupPlan kReleaseAt8Plan(kReleaseAt8Steps);
}  // namespace

template <unsigned Offset, unsigned Entry = 0>
void ReleaseSubobject([[maybe_unused]] void* object,
                      [[maybe_unused]] unsigned argument) {
    if constexpr (Entry != 0) {
        constexpr unsigned ExpectedOffset =
            (Entry == 0x00621880u || Entry == 0x006248a0u ||
             Entry == 0x00624e20u) ? 8u : 4u;
        static_assert(Offset == ExpectedOffset);
        constexpr auto handler = Offset == 4
            ? &platform::NativeCleanupHandler<kReleaseAt4Plan>
            : &platform::NativeCleanupHandler<kReleaseAt8Plan>;
        asm volatile(
            ".intel_syntax noprefix\n\t"
            "push -1\n\t"
            "push offset %c[handler]\n\t"
            "mov eax,DWORD PTR fs:[0]\n\t"
            "push eax\n\t"
            "mov DWORD PTR fs:[0],esp\n\t"
            "push ecx\n\t"
            "mov eax,DWORD PTR [esp+0x14]\n\t"
            "lea ecx,[eax+%c[offset]]\n\t"
            "mov DWORD PTR [esp+0x14],eax\n\t"
            "mov DWORD PTR [esp],ecx\n\t"
            "test ecx,ecx\n\t"
            "mov DWORD PTR [esp+0xc],0\n\t"
            "je .Lsubrelease_done_%=\n\t"
            "mov eax,DWORD PTR [esp+0x18]\n\t"
            "push eax\n\t"
            "call " NFS_ASM_CODE(6098416) "\n\t"
            ".Lsubrelease_done_%=:\n\t"
            "mov ecx,DWORD PTR [esp+4]\n\t"
            "mov DWORD PTR fs:[0],ecx\n\t"
            "add esp,0x10\n\t"
            "ret\n\t"
            ".att_syntax prefix"
            :
            : [handler] "i"(handler), [offset] "i"(Offset)
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
        __builtin_unreachable();
    } else {
        void* const subobject = static_cast<unsigned char*>(object) + Offset;
        if (subobject != nullptr) {
            ::nfs::CodeAt<ReleaseFn>(0x005d0df0u)(subobject, argument);
        }
    }
}

}  // namespace nfs::message

NFS_BIND_CODE(0x006213d0, nfs::message::ReleaseSubobject<0x4u, 0x006213d0u>);
NFS_DIAGNOSTIC_CODE(0x006213d0, nfs::message::ReleaseSubobject<0x4u, 0x006213d0u>);
NFS_BIND_CODE(0x00621440, nfs::message::ReleaseSubobject<0x4u, 0x00621440u>);
NFS_DIAGNOSTIC_CODE(0x00621440, nfs::message::ReleaseSubobject<0x4u, 0x00621440u>);
NFS_BIND_CODE(0x006215c0, nfs::message::ReleaseSubobject<0x4u, 0x006215c0u>);
NFS_DIAGNOSTIC_CODE(0x006215c0, nfs::message::ReleaseSubobject<0x4u, 0x006215c0u>);
NFS_BIND_CODE(0x00621880, nfs::message::ReleaseSubobject<0x8u, 0x00621880u>);
NFS_DIAGNOSTIC_CODE(0x00621880, nfs::message::ReleaseSubobject<0x8u, 0x00621880u>);
NFS_BIND_CODE(0x00621960, nfs::message::ReleaseSubobject<0x4u, 0x00621960u>);
NFS_DIAGNOSTIC_CODE(0x00621960, nfs::message::ReleaseSubobject<0x4u, 0x00621960u>);
NFS_BIND_CODE(0x00621bf0, nfs::message::ReleaseSubobject<0x4u, 0x00621bf0u>);
NFS_DIAGNOSTIC_CODE(0x00621bf0, nfs::message::ReleaseSubobject<0x4u, 0x00621bf0u>);
NFS_BIND_CODE(0x00621c70, nfs::message::ReleaseSubobject<0x4u, 0x00621c70u>);
NFS_DIAGNOSTIC_CODE(0x00621c70, nfs::message::ReleaseSubobject<0x4u, 0x00621c70u>);
NFS_BIND_CODE(0x00621f20, nfs::message::ReleaseSubobject<0x4u, 0x00621f20u>);
NFS_DIAGNOSTIC_CODE(0x00621f20, nfs::message::ReleaseSubobject<0x4u, 0x00621f20u>);
NFS_BIND_CODE(0x00622250, nfs::message::ReleaseSubobject<0x4u, 0x00622250u>);
NFS_DIAGNOSTIC_CODE(0x00622250, nfs::message::ReleaseSubobject<0x4u, 0x00622250u>);
NFS_BIND_CODE(0x00622410, nfs::message::ReleaseSubobject<0x4u, 0x00622410u>);
NFS_DIAGNOSTIC_CODE(0x00622410, nfs::message::ReleaseSubobject<0x4u, 0x00622410u>);
NFS_BIND_CODE(0x00622960, nfs::message::ReleaseSubobject<0x4u, 0x00622960u>);
NFS_DIAGNOSTIC_CODE(0x00622960, nfs::message::ReleaseSubobject<0x4u, 0x00622960u>);
NFS_BIND_CODE(0x00622e60, nfs::message::ReleaseSubobject<0x4u, 0x00622e60u>);
NFS_DIAGNOSTIC_CODE(0x00622e60, nfs::message::ReleaseSubobject<0x4u, 0x00622e60u>);
NFS_BIND_CODE(0x00623380, nfs::message::ReleaseSubobject<0x4u, 0x00623380u>);
NFS_DIAGNOSTIC_CODE(0x00623380, nfs::message::ReleaseSubobject<0x4u, 0x00623380u>);
NFS_BIND_CODE(0x006238b0, nfs::message::ReleaseSubobject<0x4u, 0x006238b0u>);
NFS_DIAGNOSTIC_CODE(0x006238b0, nfs::message::ReleaseSubobject<0x4u, 0x006238b0u>);
NFS_BIND_CODE(0x00623a40, nfs::message::ReleaseSubobject<0x4u, 0x00623a40u>);
NFS_DIAGNOSTIC_CODE(0x00623a40, nfs::message::ReleaseSubobject<0x4u, 0x00623a40u>);
NFS_BIND_CODE(0x00623b40, nfs::message::ReleaseSubobject<0x4u, 0x00623b40u>);
NFS_DIAGNOSTIC_CODE(0x00623b40, nfs::message::ReleaseSubobject<0x4u, 0x00623b40u>);
NFS_BIND_CODE(0x00623cc0, nfs::message::ReleaseSubobject<0x4u, 0x00623cc0u>);
NFS_DIAGNOSTIC_CODE(0x00623cc0, nfs::message::ReleaseSubobject<0x4u, 0x00623cc0u>);
NFS_BIND_CODE(0x00623d40, nfs::message::ReleaseSubobject<0x4u, 0x00623d40u>);
NFS_DIAGNOSTIC_CODE(0x00623d40, nfs::message::ReleaseSubobject<0x4u, 0x00623d40u>);
NFS_BIND_CODE(0x00624470, nfs::message::ReleaseSubobject<0x4u, 0x00624470u>);
NFS_DIAGNOSTIC_CODE(0x00624470, nfs::message::ReleaseSubobject<0x4u, 0x00624470u>);
NFS_BIND_CODE(0x006246b0, nfs::message::ReleaseSubobject<0x4u, 0x006246b0u>);
NFS_DIAGNOSTIC_CODE(0x006246b0, nfs::message::ReleaseSubobject<0x4u, 0x006246b0u>);
NFS_BIND_CODE(0x006247c0, nfs::message::ReleaseSubobject<0x4u, 0x006247c0u>);
NFS_DIAGNOSTIC_CODE(0x006247c0, nfs::message::ReleaseSubobject<0x4u, 0x006247c0u>);
NFS_BIND_CODE(0x006248a0, nfs::message::ReleaseSubobject<0x8u, 0x006248a0u>);
NFS_DIAGNOSTIC_CODE(0x006248a0, nfs::message::ReleaseSubobject<0x8u, 0x006248a0u>);
NFS_BIND_CODE(0x00624bd0, nfs::message::ReleaseSubobject<0x4u, 0x00624bd0u>);
NFS_DIAGNOSTIC_CODE(0x00624bd0, nfs::message::ReleaseSubobject<0x4u, 0x00624bd0u>);
NFS_BIND_CODE(0x00624e20, nfs::message::ReleaseSubobject<0x8u, 0x00624e20u>);
NFS_DIAGNOSTIC_CODE(0x00624e20, nfs::message::ReleaseSubobject<0x8u, 0x00624e20u>);
NFS_BIND_CODE(0x00625190, nfs::message::ReleaseSubobject<0x4u, 0x00625190u>);
NFS_DIAGNOSTIC_CODE(0x00625190, nfs::message::ReleaseSubobject<0x4u, 0x00625190u>);
NFS_BIND_CODE(0x00625300, nfs::message::ReleaseSubobject<0x4u, 0x00625300u>);
NFS_DIAGNOSTIC_CODE(0x00625300, nfs::message::ReleaseSubobject<0x4u, 0x00625300u>);
NFS_BIND_CODE(0x006257f0, nfs::message::ReleaseSubobject<0x4u, 0x006257f0u>);
NFS_DIAGNOSTIC_CODE(0x006257f0, nfs::message::ReleaseSubobject<0x4u, 0x006257f0u>);
