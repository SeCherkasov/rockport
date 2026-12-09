#include "game/file/filesystem/path_service.h"
#include "game/runtime/security_cookie_storage.h"
#include "platform/native_seh_unwind.h"
#include "game/memory/runtime_memory.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "game/runtime/locale/characters.h"
#include "core/hook.h"
#include "core/original.h"
#include "platform/files.h"
#include "platform/native_stack_guard.h"

#include <cstddef>

#define NFS_CURRENT_DRIVE_STACK_SCOPE_SYMBOL "nfs_current_drive_stack_scope"
#define NFS_CURRENT_DRIVE_STACK_FILTER_SYMBOL "nfs_current_drive_stack_filter"
#define NFS_CURRENT_DRIVE_STACK_HANDLER_SYMBOL "nfs_current_drive_stack_handler"

namespace nfs::file {

extern "C" int CurrentDriveStackFilter() __asm__(NFS_CURRENT_DRIVE_STACK_FILTER_SYMBOL);
extern "C" void CurrentDriveStackHandler() __asm__(NFS_CURRENT_DRIVE_STACK_HANDLER_SYMBOL);

extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    currentDriveStackScope __asm__(NFS_CURRENT_DRIVE_STACK_SCOPE_SYMBOL) = {
        0xffffffffu, &CurrentDriveStackFilter, &CurrentDriveStackHandler,
    };

namespace {
constexpr unsigned kLocalPathCapacity = 0x105;

// The native frame places this view at EBP-0x134, immediately below its
// stack cookie. The SEH handler shares these slots with the probe.
struct CurrentDriveFrame {
    char* volatile directory;
    volatile unsigned ownsDirectory;
    volatile unsigned length;
    char local[kLocalPathCapacity];
};
static_assert(offsetof(CurrentDriveFrame, directory) == 0);
static_assert(offsetof(CurrentDriveFrame, ownsDirectory) == 4);
static_assert(offsetof(CurrentDriveFrame, length) == 8);
static_assert(offsetof(CurrentDriveFrame, local) == 0xc);
static_assert(sizeof(CurrentDriveFrame) == 0x114);

bool NeedsDirectoryBuffer(unsigned length) {
    // 0x85E293 uses a signed comparison on the host's returned DWORD.
    return static_cast<int>(length) >= static_cast<int>(kLocalPathCapacity);
}

__attribute__((noipa, force_align_arg_pointer))
unsigned ReadWorkingDirectory(CurrentDriveFrame& frame) {
    frame.directory = frame.local;
    frame.ownsDirectory = 0;
    frame.length = 0;
    const unsigned length = platform::files::WorkingDirectory(sizeof(frame.local), frame.local);
    frame.length = length;
    return NeedsDirectoryBuffer(length) ? (length + 4u) & ~3u : 0;
}

__attribute__((noipa, force_align_arg_pointer))
void AllocateDirectoryFallback(CurrentDriveFrame& frame) {
    auto* const directory = static_cast<char*>(memory::runtime::Allocate(frame.length + 1u));
    frame.directory = directory;
    if (directory == nullptr) {
        frame.length = 0;
    } else {
        frame.ownsDirectory = 1;
    }
}

__attribute__((noipa, force_align_arg_pointer))
int FinishCurrentDrive(CurrentDriveFrame& frame, bool retry) {
    if (retry && frame.length != 0) {
        char* const directory = frame.directory;
        const unsigned capacity = frame.length + 1u;
        frame.length = platform::files::WorkingDirectory(capacity, directory);
    }
    int drive = 0;
    if (frame.length != 0) {
        const auto* const directory = reinterpret_cast<const unsigned char*>(frame.directory);
        if (directory[1] == ':') {
            const unsigned upper = static_cast<unsigned>(runtime::LocaleCharacters::ToUpper(directory[0]));
            drive = static_cast<int>(upper - 0x40u);
        }
    }
    if (frame.ownsDirectory != 0) memory::runtime::Release(frame.directory);
    return drive;
}
}  // namespace

// 0x85E220: preserve the native alloca frame. The stack probe returns its
// buffer in ESP, and SEH enters the recovery label with the same EBP.
__attribute__((naked, noipa)) int PathService::CurrentDrive() {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl $-1\n\t"
        "pushl $" NFS_CURRENT_DRIVE_STACK_SCOPE_SYMBOL "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "movl %%fs:0,%%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%esp,%%fs:0\n\t"
        "subl $0x128,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-0x20(%%ebp)\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-324\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-328\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-332\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "leal -0x134(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[readDirectory]\n\t"
        "addl $4,%%esp\n\t"
        "testl %%eax,%%eax\n\t"
        "jz .Lcurrent_drive_short_%=\n\t"
        "movl $0,-4(%%ebp)\n\t"
        "call %P[probe]\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl %%esp,-0x134(%%ebp)\n\t"
        "jmp .Lcurrent_drive_leave_probe_%=\n\t"
        ".globl " NFS_CURRENT_DRIVE_STACK_FILTER_SYMBOL "\n"
        NFS_CURRENT_DRIVE_STACK_FILTER_SYMBOL ":\n\t" // 0x85E2CF: select the native handler.
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_CURRENT_DRIVE_STACK_HANDLER_SYMBOL "\n"
        NFS_CURRENT_DRIVE_STACK_HANDLER_SYMBOL ":\n\t" // 0x85E2D5: recover the original stack top.
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "leal -0x134(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[allocateFallback]\n\t"
        "addl $4,%%esp\n\t"
        ".Lcurrent_drive_leave_probe_%=:\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "pushl $1\n\t"
        "jmp .Lcurrent_drive_finish_%=\n\t"
        ".Lcurrent_drive_short_%=:\n\t"
        "pushl $0\n\t"
        ".Lcurrent_drive_finish_%=:\n\t"
        "leal -0x134(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[finish]\n\t"
        "addl $8,%%esp\n\t"
        "leal -0x144(%%ebp),%%esp\n\t"
        "movl -0x10(%%ebp),%%ecx\n\t"
        "movl %%ecx,%%fs:0\n\t"
        "movl -0x20(%%ebp),%%ecx\n\t"
        "call %P[checkCookie]\n\t"
        "popl %%edi\n\t"
        ".cfi_restore 7\n\t"
        "popl %%esi\n\t"
        ".cfi_restore 6\n\t"
        "popl %%ebx\n\t"
        ".cfi_restore 3\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret"
        :
        : [readDirectory] "i"(&ReadWorkingDirectory),
          [probe] "i"(&platform::ProbeStackPages),
          [allocateFallback] "i"(&AllocateDirectoryFallback),
          [finish] "i"(&FinishCurrentDrive),
          [checkCookie] "i"(&runtime::StackCookie::CheckNative)
        : "memory");
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0085e220, nfs::file::PathService::CurrentDrive);
NFS_DIAGNOSTIC_CODE(0x0085e220, nfs::file::PathService::CurrentDrive);
