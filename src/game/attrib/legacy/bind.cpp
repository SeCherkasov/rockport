#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/attrib.h"

#include "core/hook.h"
#include "platform/native_frame_unwind.h"

// The generated accessors of the attribute system: one set per class the game
// reads out of attributes.bin.
//
// The game does not read attributes by name at runtime. Every class that has a
// record in the database also has a small block of functions built for it —
// bind a handle to a collection of that class, and ask how many values one
// named attribute holds. They are generated, so within each of the three
// shapes below every copy is the same instruction for instruction, and the only
// thing that distinguishes one class from another is a hash and a size.
//
// The size is the class's record size, and it is only ever handed to
// DefaultValuePtr, which ignores it and answers with the shared block of zeros.
// It is carried through anyway: it is what the original passes, and it is the
// one place the record size of each class is written down.
//
// The 0x00470730 and 0x004707E0 bind branches and registered ValueCount keys
// below retain their separately read native frames. Other generic bind-frame
// exceptional paths remain outside those repairs.

namespace nfs::attrib {
namespace {

// The unwind walker enters with the owning ValueCount frame in EBP.
// All 39 cursor frames use the same slot and have one cleanup state.
__attribute__((naked, noipa)) void DestroyValueCountCursorOnUnwind() {
    asm volatile(
        "leal -0x1c(%ebp), %ecx\n\t"
        "jmp " NFS_ASM_CODE(4533200));
}

constexpr platform::NativeCleanupStep kValueCountCleanupSteps[] = {
    {-1, &DestroyValueCountCursorOnUnwind},
};
constexpr platform::NativeCleanupPlan kValueCountCleanupPlan(kValueCountCleanupSteps);

}  // namespace

// 0x004AAC20: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xc15856dfu>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xc15856df\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004AACA0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xdadb5580u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xdadb5580\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004AAD20: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xc9218f8cu>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xc9218f8c\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004AADA0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xefbca3c9u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xefbca3c9\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004AB680: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x09925106u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x9925106\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004ABE60: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x4166fa80u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x4166fa80\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004AD280: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xf2d90101u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xf2d90101\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004D1F20: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xa311c644u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xa311c644\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004D21F0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x50eab0e6u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x50eab0e6\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004D22B0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x8ae8bee0u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x8ae8bee0\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004D2370: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x0e9bfb66u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xe9bfb66\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x004D2530: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xee501c6au>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xee501c6a\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00511330: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xf9a7d5f7u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xf9a7d5f7\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x005113B0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xb54d4a41u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xb54d4a41\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00564F10: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x737714deu>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x737714de\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x0056D1B0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x1002ea65u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x1002ea65\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x005D97A0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned __attribute__((naked, noipa)) NFS_THISCALL ValueCount<0xd5a174aau>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xd5a174aa\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}


// 0x005D9AB0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x916e0e78u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x916e0e78\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x005D9C80: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x56e1436du>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x56e1436d\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x005DA0F0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x5839fa1au>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x5839fa1a\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x005DA7A0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xa7ef40efu>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xa7ef40ef\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00603B50: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x50104d90u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x50104d90\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00603BD0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x822179d1u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x822179d1\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00603C50: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xfc8995c8u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xfc8995c8\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x006688F0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x104e9d16u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x104e9d16\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00669A10: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xda5f19f9u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xda5f19f9\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x006E84A0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x0dfc2418u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xdfc2418\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x006FE0F0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xc8c5d475u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xc8c5d475\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x006FE330: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x4710d6d5u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x4710d6d5\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00402C80: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x489212dau>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x489212da\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00402FB0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x5c2a7972u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x5c2a7972\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00403580: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x3c6dbcb3u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x3c6dbcb3\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00403600: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xa73c3512u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xa73c3512\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00403680: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xebd53935u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xebd53935\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x00403B70: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x94e3c795u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x94e3c795\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x005D95A0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xf380286bu>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xf380286b\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x005D96A0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xbaf89280u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xbaf89280\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x005D9EE0: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0xb671abb6u>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0xb671abb6\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x005DA520: thiscall, no stack arguments, unsigned EAX, bare RET.
template <>
unsigned NFS_THISCALL ValueCount<0x7b6d296eu>([[maybe_unused]] CollectionHandle*) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push 0xffffffff\n\t"
        "push offset %c[handler]\n\t"
        "mov eax,fs:0x0\n\t"
        "push eax\n\t"
        "mov DWORD PTR fs:0x0,esp\n\t"
        "sub esp,0x10\n\t"
        "push esi\n\t"
        "push 0x7b6d296e\n\t"
        "lea eax,[esp+0x8]\n\t"
        "push eax\n\t"
        "call " NFS_ASM_CODE(4540096) "\n\t"
        "mov ecx,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0x0\n\t"
        "call " NFS_ASM_CODE(4533568) "\n\t"
        "lea ecx,[esp+0x4]\n\t"
        "mov esi,eax\n\t"
        "mov DWORD PTR [esp+0x1c],0xffffffff\n\t"
        "call " NFS_ASM_CODE(4533200) "\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,esi\n\t"
        "pop esi\n\t"
        "mov DWORD PTR fs:0x0,ecx\n\t"
        "add esp,0x1c\n\t"
        "ret\n\t"
        ".att_syntax prefix"
        :
        : [handler] "i"(&platform::NativeCleanupHandler<kValueCountCleanupPlan>)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The collection every class keeps for the case where the asked-for one is
// not there; lookup.cpp knows it by the same number.
constexpr unsigned kDefaultCollectionKey = 0xeec2271au;

// Bind a handle to a collection that the caller has already resolved — either
// as a Collection* or as a reference that resolves to one. Which of the two it
// is, is the instantiation's business; both initialisers have the same shape.
//
// The default afterwards is what makes an unbound handle readable: a handle
// whose collection is missing keeps a base of zero, and every read through it
// would be a read through null. Pointing it at the block of zeros instead means
// a missing collection answers with the default of every attribute rather than
// crashing.
template <class T>
CollectionHandle* NFS_THISCALL HandleBind(CollectionHandle* self, void* source,
                                          unsigned unknown_0c,
                                          void* unknown_00) {
    // The second argument is a Collection* for one initialiser and a
    // CollectionRef* for the other; the cast picks whichever this
    // instantiation was built with.
    T::Init(self, static_cast<typename T::Source*>(source), unknown_0c,
            unknown_00);
    if (self->base == 0) {
        self->base =
            reinterpret_cast<unsigned>(DefaultValuePtr(T::kRecordSize));
    }
    return self;
}

CollectionHandle* NFS_THISCALL CollectionHandle::BindPhysicsVehicle(
    [[maybe_unused]] CollectionHandle* self, [[maybe_unused]] unsigned key,
    [[maybe_unused]] unsigned extra, [[maybe_unused]] void* context) {
    // 0x004E4EA0: literal native frame, including state-0 handle release.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        ".byte 0x6a,0xff\n\t"  // 0x004E4EA0 push   0xffffffff
        ".byte 0x68\n\t"  // 0x004E4EA2 push   0x86cd98
        ".long " NFS_ASM_CODE(8834456) "\n\t"
        ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"  // 0x004E4EA7 mov    eax,fs:0x0
        ".byte 0x50\n\t"  // 0x004E4EAD push   eax
        ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"  // 0x004E4EAE mov    DWORD PTR fs:0x0,esp
        ".byte 0x51\n\t"  // 0x004E4EB5 push   ecx
        ".byte 0x8b,0x44,0x24,0x1c\n\t"  // 0x004E4EB6 mov    eax,DWORD PTR [esp+0x1c]
        ".byte 0x8b,0x54,0x24,0x14\n\t"  // 0x004E4EBA mov    edx,DWORD PTR [esp+0x14]
        ".byte 0x56\n\t"  // 0x004E4EBE push   esi
        ".byte 0x8b,0xf1\n\t"  // 0x004E4EBF mov    esi,ecx
        ".byte 0x8b,0x4c,0x24,0x1c\n\t"  // 0x004E4EC1 mov    ecx,DWORD PTR [esp+0x1c]
        ".byte 0x50\n\t"  // 0x004E4EC5 push   eax
        ".byte 0x51\n\t"  // 0x004E4EC6 push   ecx
        ".byte 0x52\n\t"  // 0x004E4EC7 push   edx
        ".byte 0x68,0x8f,0xec,0x97,0x4a\n\t"  // 0x004E4EC8 push   0x4a97ec8f
        ".byte 0x89,0x74,0x24,0x14\n\t"  // 0x004E4ECD mov    DWORD PTR [esp+0x14],esi
        ".byte 0xe8\n\t"  // 0x004E4ED1 call   0x455fd0
        ".long " NFS_ASM_CODE(4546512) " - . - 4\n\t"
        ".byte 0x83,0xc4,0x08\n\t"  // 0x004E4ED6 add    esp,0x8
        ".byte 0x50\n\t"  // 0x004E4ED9 push   eax
        ".byte 0x8b,0xce\n\t"  // 0x004E4EDA mov    ecx,esi
        ".byte 0xe8\n\t"  // 0x004E4EDC call   0x452380
        ".long " NFS_ASM_CODE(4531072) " - . - 4\n\t"
        ".byte 0x8b,0x46,0x08\n\t"  // 0x004E4EE1 mov    eax,DWORD PTR [esi+0x8]
        ".byte 0x85,0xc0\n\t"  // 0x004E4EE4 test   eax,eax
        ".byte 0xc7,0x44,0x24,0x10,0x00,0x00,0x00,0x00\n\t"  // 0x004E4EE6 mov    DWORD PTR [esp+0x10],0x0
        ".byte 0x75,0x0d\n\t"  // 0x004E4EEE jne    0x4e4efd
        ".byte 0x6a,0x50\n\t"  // 0x004E4EF0 push   0x50
        ".byte 0xe8\n\t"  // 0x004E4EF2 call   0x6269b0
        ".long " NFS_ASM_CODE(6449584) " - . - 4\n\t"
        ".byte 0x83,0xc4,0x04\n\t"  // 0x004E4EF7 add    esp,0x4
        ".byte 0x89,0x46,0x08\n\t"  // 0x004E4EFA mov    DWORD PTR [esi+0x8],eax
        ".byte 0x8b,0x4c,0x24,0x08\n\t"  // 0x004E4EFD mov    ecx,DWORD PTR [esp+0x8]
        ".byte 0x8b,0xc6\n\t"  // 0x004E4F01 mov    eax,esi
        ".byte 0x5e\n\t"  // 0x004E4F03 pop    esi
        ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"  // 0x004E4F04 mov    DWORD PTR fs:0x0,ecx
        ".byte 0x83,0xc4,0x10\n\t"  // 0x004E4F0B add    esp,0x10
        ".byte 0xc2,0x0c,0x00\n\t"  // 0x004E4F0E ret    0xc
        NFS_ASM_ENTRY(8834448)
        ".byte 0x8b,0x4d,0xf0\n\t"  // 0x0086CD90 mov    ecx,DWORD PTR [ebp-0x10]
        ".byte 0xe9\n\t"  // 0x0086CD93 jmp    0x45a430
        ".long " NFS_ASM_CODE(4564016) " - . - 4\n\t"
        NFS_ASM_ENTRY(8834456)
        ".byte 0xb8\n\t"  // 0x0086CD98 mov    eax,0x8cee84
        ".long " NFS_ASM_AT(rdata_008CEE84, +0x0, 0x008cee84) "\n\t"
        ".byte 0xe9\n\t"  // 0x0086CD9D jmp    0x7c4cd0
        ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The same, for a caller that has only the collection's name. The class is the
// instantiation's own and is spelled out as a hash.
template <class T>
CollectionHandle* NFS_THISCALL HandleBindByKey([[maybe_unused]] CollectionHandle* self,
                                               [[maybe_unused]] unsigned collection_key,
                                               [[maybe_unused]] unsigned unknown_0c,
                                               [[maybe_unused]] void* unknown_00) {
    if constexpr (T::kClassKey == 0xa5b543b7u && T::kRecordSize == 0x120u) {
        // 0x00470730: native lifetime during the default-value callback.
        asm volatile(
            ".intel_syntax noprefix\n\t"
            "push -1\n\t"  // 0x00470730
            "push offset " NFS_ASM_CODE(8823240) "\n\t"  // 0x00470732
            "mov eax, dword ptr fs:[0]\n\t"  // 0x00470737
            "push eax\n\t"  // 0x0047073D
            "mov dword ptr fs:[0], esp\n\t"  // 0x0047073E
            "push ecx\n\t"  // 0x00470745
            "mov eax, dword ptr [esp + 0x1c]\n\t"  // 0x00470746
            "mov edx, dword ptr [esp + 0x14]\n\t"  // 0x0047074A
            "push esi\n\t"  // 0x0047074E
            "mov esi, ecx\n\t"  // 0x0047074F
            "mov ecx, dword ptr [esp + 0x1c]\n\t"  // 0x00470751
            "push eax\n\t"  // 0x00470755
            "push ecx\n\t"  // 0x00470756
            "push edx\n\t"  // 0x00470757
            "push 0xa5b543b7\n\t"  // 0x00470758
            "mov dword ptr [esp + 0x14], esi\n\t"  // 0x0047075D
            "call " NFS_ASM_CODE(4546512) "\n\t"  // 0x00470761
            "add esp, 8\n\t"  // 0x00470766
            "push eax\n\t"  // 0x00470769
            "mov ecx, esi\n\t"  // 0x0047076A
            "call " NFS_ASM_CODE(4531072) "\n\t"  // 0x0047076C
            "mov eax, dword ptr [esi + 8]\n\t"  // 0x00470771
            "test eax, eax\n\t"  // 0x00470774
            "mov dword ptr [esp + 0x10], 0\n\t"  // 0x00470776
            "jne .Lskin_ctor_00470790_%=\n\t"  // 0x0047077E
            "push 0x120\n\t"  // 0x00470780
            "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x00470785
            "add esp, 4\n\t"  // 0x0047078A
            "mov dword ptr [esi + 8], eax\n\t"  // 0x0047078D
            ".Lskin_ctor_00470790_%=:\n\t"
            "mov ecx, dword ptr [esp + 8]\n\t"  // 0x00470790
            "mov eax, esi\n\t"  // 0x00470794
            "pop esi\n\t"  // 0x00470796
            "mov dword ptr fs:[0], ecx\n\t"  // 0x00470797
            "add esp, 0x10\n\t"  // 0x0047079E
            "ret 0xc\n\t"  // 0x004707A1
            NFS_ASM_ENTRY(8823232)  // 0x0086A1C0: original native entry.
            "mov ecx, dword ptr [ebp - 0x10]\n\t"  // 0x0086A1C0
            "jmp " NFS_ASM_CODE(4564016) "\n\t"  // 0x0086A1C3
            NFS_ASM_ENTRY(8823240)  // 0x0086A1C8: original native entry.
            "mov eax, offset " NFS_ASM_AT(rdata_008CC134, +0x8, 0x008cc13c) "\n\t"  // 0x0086A1C8
            "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"  // 0x0086A1CD
            ".att_syntax prefix"
            :
            :
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
        __builtin_unreachable();
    } else if constexpr (T::kClassKey == 0x93c171e4u && T::kRecordSize == 0x78u) {
        // 0x004707E0: state-0 handle cleanup during the default-value callback.
        asm volatile(
            ".intel_syntax noprefix\n\t"
            "push -1\n\t"  // 0x004707E0
            "push offset " NFS_ASM_CODE(8823272) "\n\t"  // 0x004707E2
            "mov eax, dword ptr fs:[0]\n\t"  // 0x004707E7
            "push eax\n\t"  // 0x004707ED
            "mov dword ptr fs:[0], esp\n\t"  // 0x004707EE
            "push ecx\n\t"  // 0x004707F5
            "mov eax, dword ptr [esp + 0x1c]\n\t"  // 0x004707F6
            "mov edx, dword ptr [esp + 0x14]\n\t"  // 0x004707FA
            "push esi\n\t"  // 0x004707FE
            "mov esi, ecx\n\t"  // 0x004707FF
            "mov ecx, dword ptr [esp + 0x1c]\n\t"  // 0x00470801
            "push eax\n\t"  // 0x00470805
            "push ecx\n\t"  // 0x00470806
            "push edx\n\t"  // 0x00470807
            "push 0x93c171e4\n\t"  // 0x00470808
            "mov dword ptr [esp + 0x14], esi\n\t"  // 0x0047080D
            "call " NFS_ASM_CODE(4546512) "\n\t"  // 0x00470811
            "add esp, 8\n\t"  // 0x00470816
            "push eax\n\t"  // 0x00470819
            "mov ecx, esi\n\t"  // 0x0047081A
            "call " NFS_ASM_CODE(4531072) "\n\t"  // 0x0047081C
            "mov eax, dword ptr [esi + 8]\n\t"  // 0x00470821
            "test eax, eax\n\t"  // 0x00470824
            "mov dword ptr [esp + 0x10], 0\n\t"  // 0x00470826
            "jne .Lcamera_bind_0047083d_%=\n\t"  // 0x0047082E
            "push 0x78\n\t"  // 0x00470830
            "call " NFS_ASM_CODE(6449584) "\n\t"  // 0x00470832
            "add esp, 4\n\t"  // 0x00470837
            "mov dword ptr [esi + 8], eax\n\t"  // 0x0047083A
            ".Lcamera_bind_0047083d_%=:\n\t"
            "mov ecx, dword ptr [esp + 8]\n\t"  // 0x0047083D
            "mov eax, esi\n\t"  // 0x00470841
            "pop esi\n\t"  // 0x00470843
            "mov dword ptr fs:[0], ecx\n\t"  // 0x00470844
            "add esp, 0x10\n\t"  // 0x0047084B
            "ret 0xc\n\t"  // 0x0047084E
            NFS_ASM_ENTRY(8823264)  // 0x0086A1E0: original native entry.
            "mov ecx, dword ptr [ebp - 0x10]\n\t"  // 0x0086A1E0
            "jmp " NFS_ASM_CODE(4564016) "\n\t"  // 0x0086A1E3
            NFS_ASM_ENTRY(8823272)  // 0x0086A1E8: original native entry.
            "mov eax, offset " NFS_ASM_AT(rdata_008CC158, +0x8, 0x008cc160) "\n\t"  // 0x0086A1E8
            "jmp " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL "\n\t"  // 0x0086A1ED
            ".att_syntax prefix"
            :
            :
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
        __builtin_unreachable();
    } else {
        Collection* const collection = FindCollection(T::kClassKey, collection_key);
        HandleInit(self, collection, unknown_0c, unknown_00);
        if (self->base == 0) {
            self->base =
                reinterpret_cast<unsigned>(DefaultValuePtr(T::kRecordSize));
        }
        return self;
    }
}


// A third shape next to the two above: the handle is built from another handle
// rather than from a collection or a name, and the copy is HandleCopy.
template <class T>
CollectionHandle* NFS_THISCALL HandleBindCopy(CollectionHandle* self,
                                              const CollectionHandle* other) {
    HandleCopy(self, other);
    if (self->base == 0) {
        self->base =
            reinterpret_cast<unsigned>(DefaultValuePtr(T::kRecordSize));
    }
    return self;
}

// A fourth: bind by name as above, and where that leaves the handle without a
// collection at all, put the class's default collection there. Eleven copies,
// each of them standing in front of one of the HandleBindByKey above and
// naming the same class -- the classes are the game's own: rigidbodyspecs,
// tires, chassis, brakes, engine, transmission, induction, nos.
//
// The pvehicle branch retains its separately read state-0 native frame.
// Exceptional paths of the other generic default-bind entries remain open.
template <class T>
CollectionHandle* NFS_THISCALL HandleBindByKeyOrDefault(
    CollectionHandle* self, unsigned collection_key) {
    if constexpr (T::kClassKey == 0x4a97ec8fu && T::kRecordSize == 0x50u) {
        // 0x006A5280: retain the independently read state-0 default-bind cleanup.
        asm volatile(
            ".intel_syntax noprefix\n\t"
            ".byte 0x6a,0xff\n\t"  // 0x006A5280 push   0xffffffff
            ".byte 0x68\n\t"  // 0x006A5282 push   0x87ca78
            ".long " NFS_ASM_CODE(8899192) "\n\t"
            ".byte 0x64,0xa1,0x00,0x00,0x00,0x00\n\t"  // 0x006A5287 mov    eax,fs:0x0
            ".byte 0x50\n\t"  // 0x006A528D push   eax
            ".byte 0x64,0x89,0x25,0x00,0x00,0x00,0x00\n\t"  // 0x006A528E mov    DWORD PTR fs:0x0,esp
            ".byte 0x51\n\t"  // 0x006A5295 push   ecx
            ".byte 0x8b,0x44,0x24,0x14\n\t"  // 0x006A5296 mov    eax,DWORD PTR [esp+0x14]
            ".byte 0x56\n\t"  // 0x006A529A push   esi
            ".byte 0x6a,0x00\n\t"  // 0x006A529B push   0x0
            ".byte 0x6a,0x00\n\t"  // 0x006A529D push   0x0
            ".byte 0x8b,0xf1\n\t"  // 0x006A529F mov    esi,ecx
            ".byte 0x50\n\t"  // 0x006A52A1 push   eax
            ".byte 0x89,0x74,0x24,0x10\n\t"  // 0x006A52A2 mov    DWORD PTR [esp+0x10],esi
            ".byte 0xe8\n\t"  // 0x006A52A6 call   0x4e4ea0
            ".long " NFS_ASM_CODE(5131936) " - . - 4\n\t"
            ".byte 0x8b,0x46,0x04\n\t"  // 0x006A52AB mov    eax,DWORD PTR [esi+0x4]
            ".byte 0x85,0xc0\n\t"  // 0x006A52AE test   eax,eax
            ".byte 0xc7,0x44,0x24,0x10,0x00,0x00,0x00,0x00\n\t"  // 0x006A52B0 mov    DWORD PTR [esp+0x10],0x0
            ".byte 0x75,0x1a\n\t"  // 0x006A52B8 jne    0x6a52d4
            ".byte 0x68,0x1a,0x27,0xc2,0xee\n\t"  // 0x006A52BA push   0xeec2271a
            ".byte 0x68,0x8f,0xec,0x97,0x4a\n\t"  // 0x006A52BF push   0x4a97ec8f
            ".byte 0xe8\n\t"  // 0x006A52C4 call   0x455fd0
            ".long " NFS_ASM_CODE(4546512) " - . - 4\n\t"
            ".byte 0x83,0xc4,0x08\n\t"  // 0x006A52C9 add    esp,0x8
            ".byte 0x50\n\t"  // 0x006A52CC push   eax
            ".byte 0x8b,0xce\n\t"  // 0x006A52CD mov    ecx,esi
            ".byte 0xe8\n\t"  // 0x006A52CF call   0x45a760
            ".long " NFS_ASM_CODE(4564832) " - . - 4\n\t"
            ".byte 0x8b,0x4c,0x24,0x08\n\t"  // 0x006A52D4 mov    ecx,DWORD PTR [esp+0x8]
            ".byte 0x8b,0xc6\n\t"  // 0x006A52D8 mov    eax,esi
            ".byte 0x5e\n\t"  // 0x006A52DA pop    esi
            ".byte 0x64,0x89,0x0d,0x00,0x00,0x00,0x00\n\t"  // 0x006A52DB mov    DWORD PTR fs:0x0,ecx
            ".byte 0x83,0xc4,0x10\n\t"  // 0x006A52E2 add    esp,0x10
            ".byte 0xc2,0x04,0x00\n\t"  // 0x006A52E5 ret    0x4
            NFS_ASM_ENTRY(8899184)
            ".byte 0x8b,0x4d,0xf0\n\t"  // 0x0087CA70 mov    ecx,DWORD PTR [ebp-0x10]
            ".byte 0xe9\n\t"  // 0x0087CA73 jmp    0x403c90
            ".long " NFS_ASM_CODE(4209808) " - . - 4\n\t"
            NFS_ASM_ENTRY(8899192)
            ".byte 0xb8\n\t"  // 0x0087CA78 mov    eax,0x8dfeac
            ".long " NFS_ASM_AT(rdata_008DFEAC, +0x0, 0x008dfeac) "\n\t"
            ".byte 0xe9\n\t"  // 0x0087CA7D jmp    0x7c4cd0
            ".long " NFS_ENTER_CXX_EXCEPTION_FRAME_SYMBOL " - . - 4\n\t"
            ".att_syntax prefix"
            :
            :
            : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
              "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
        __builtin_unreachable();
    } else {
        HandleBindByKey<T>(self, collection_key, 0, nullptr);
        if (self->collection == nullptr) {
            HandleSetCollection(
                self, FindCollection(T::kClassKey, kDefaultCollectionKey));
        }
        return self;
    }
}

}  // namespace nfs::attrib

namespace nfs::attrib {

// The initialiser and the record size of each bound class.

// The remaining generic HandleBindCopy policies differ by record size.
struct Copy_402db0 {
    static constexpr unsigned kRecordSize = 0xc8;
};
struct Copy_407cc0 {
    static constexpr unsigned kRecordSize = 0x20;
};
struct Copy_4aa9b0 {
    static constexpr unsigned kRecordSize = 0xfc;
};
struct Copy_669910 {
    static constexpr unsigned kRecordSize = 0x20;
};
struct Copy_68a6d0 {
    static constexpr unsigned kRecordSize = 0x50;
};
struct Copy_6fe4b0 {
    static constexpr unsigned kRecordSize = 0x40;
};

struct Attrib_Gen_aivehicle_aivehicle {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0xc;
};
struct Bind_402e10 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0xc8;
};
struct Bind_403a10 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x4;
};
struct Bind_407490 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x74;
};
struct Bind_407510 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x50;
};
struct Attrib_Gen_rigidbodyspecs_rigidbodyspecs {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x108;
};
struct Bind_407630 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x20;
};
struct Bind_407d50 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x60;
};
struct Bind_4ab1c0 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x50;
};
struct Bind_4ab2c0 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x60;
};
struct Bind_4ab370 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0xa8;
};
struct Bind_4ab5d0 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x84;
};
struct Bind_4abcf0 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x40;
};
struct Bind_4d23f0 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0xa8;
};
struct Bind_4d5730 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x58;
};
struct Bind_4d57f0 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x20;
};
struct Bind_4d5910 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x10;
};
struct Bind_4dd1b0 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x10;
};
struct Bind_4fd630 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x88;
};
struct Attrib_Gen_emitterdata_emitterdata {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x118;
};
struct Bind_564d80 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x50;
};
struct Bind_564e60 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x40;
};
struct Bind_56d270 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x38;
};
struct Bind_5d9460 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x8;
};
struct Bind_6698a0 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x20;
};
struct Bind_66b970 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x1c;
};
struct Bind_66ba60 {
    using Source = CollectionRef;
    static constexpr auto Init = CollectionHandle::InitializeFromRefStorage;
    static constexpr unsigned kRecordSize = 0x14;
};
struct Bind_68b0f0 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x1c;
};
struct Bind_6fe680 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0xb4;
};
struct Bind_6fe980 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0xc8;
};
struct Bind_7327e0 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x120;
};
struct Bind_736da0 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x50;
};
struct Bind_768570 {
    using Source = Collection;
    static constexpr auto Init = HandleInit;
    static constexpr unsigned kRecordSize = 0x10;
};

// The class hash and the record size of each class looked up by name.
struct Lookup_410320 {
    static constexpr unsigned kClassKey = 0x551e22b3;
    static constexpr unsigned kRecordSize = 0xc8;
};
struct Lookup_410460 {
    static constexpr unsigned kClassKey = 0x20d08342;
    static constexpr unsigned kRecordSize = 0x4;
};
struct Lookup_470730 {
    static constexpr unsigned kClassKey = 0xa5b543b7;
    static constexpr unsigned kRecordSize = 0x120;
};
struct Lookup_4707e0 {
    static constexpr unsigned kClassKey = 0x93c171e4;
    static constexpr unsigned kRecordSize = 0x78;
};
struct Lookup_4b8a10 {
    static constexpr unsigned kClassKey = 0xd3c18f03;
    static constexpr unsigned kRecordSize = 0x40;
};
struct Lookup_4e4ea0 {
    static constexpr unsigned kClassKey = 0x4a97ec8f;
    static constexpr unsigned kRecordSize = 0x50;
};
struct Lookup_4e4f20 {
    static constexpr unsigned kClassKey = 0x50eab0e6;
    static constexpr unsigned kRecordSize = 0xa8;
};
struct Lookup_4e6b40 {
    static constexpr unsigned kClassKey = 0xd2410816;
    static constexpr unsigned kRecordSize = 0x10;
};
struct Lookup_5025c0 {
    static constexpr unsigned kClassKey = 0xc7c5806d;
    static constexpr unsigned kRecordSize = 0x2c;
};
struct Lookup_580660 {
    static constexpr unsigned kClassKey = 0x2870de90;
    static constexpr unsigned kRecordSize = 0x4;
};
struct Lookup_5e2650 {
    static constexpr unsigned kClassKey = 0xe4c3d904;
    static constexpr unsigned kRecordSize = 0x8;
};
struct Lookup_6708b0 {
    static constexpr unsigned kClassKey = 0xce70d7db;
    static constexpr unsigned kRecordSize = 0x20;
};
struct Lookup_670930 {
    static constexpr unsigned kClassKey = 0x7c90bb38;
    static constexpr unsigned kRecordSize = 0x108;
};
struct Attrib_Gen_chopperspecs_chopperspecs {
    static constexpr unsigned kClassKey = 0x5d898ee7;
    static constexpr unsigned kRecordSize = 0x6c;
};
struct Attrib_Gen_damagespecs_damagespecs {
    static constexpr unsigned kClassKey = 0xc1f0b434;
    static constexpr unsigned kRecordSize = 0x68;
};
struct Lookup_696480 {
    static constexpr unsigned kClassKey = 0xbd38d1ca;
    static constexpr unsigned kRecordSize = 0x50;
};
struct Lookup_696530 {
    static constexpr unsigned kClassKey = 0xafa210f0;
    static constexpr unsigned kRecordSize = 0x74;
};
struct Attrib_Gen_brakes_brakes {
    static constexpr unsigned kClassKey = 0x36350867;
    static constexpr unsigned kRecordSize = 0x14;
};
struct Lookup_696690 {
    static constexpr unsigned kClassKey = 0xf1f5fbc7;
    static constexpr unsigned kRecordSize = 0x60;
};
struct Attrib_Gen_transmission_transmission {
    static constexpr unsigned kClassKey = 0x07a7a3e5;
    static constexpr unsigned kRecordSize = 0x84;
};
struct Lookup_6967f0 {
    static constexpr unsigned kClassKey = 0xc92a0142;
    static constexpr unsigned kRecordSize = 0x1c;
};
struct Lookup_6968a0 {
    static constexpr unsigned kClassKey = 0xb1669f64;
    static constexpr unsigned kRecordSize = 0x20;
};
struct Lookup_6d27c0 {
    static constexpr unsigned kClassKey = 0x6ab2d241;
    static constexpr unsigned kRecordSize = 0x50;
};
struct Lookup_6ecb90 {
    static constexpr unsigned kClassKey = 0x4e8dce05;
    static constexpr unsigned kRecordSize = 0xe8;
};
struct Attrib_Gen_controller_controller {
    static constexpr unsigned kClassKey = 0x2dee1998;
    static constexpr unsigned kRecordSize = 0x8;
};
struct Lookup_744890 {
    static constexpr unsigned kClassKey = 0xaba86e60;
    static constexpr unsigned kRecordSize = 0x88;
};
struct Lookup_74b810 {
    static constexpr unsigned kClassKey = 0x339f7d3d;
    static constexpr unsigned kRecordSize = 0xe0;
};
struct Lookup_770cf0 {
    static constexpr unsigned kClassKey = 0x399ed882;
    static constexpr unsigned kRecordSize = 0x64;
};

}  // namespace nfs::attrib

NFS_BIND_CODE(0x00402bb0,
            nfs::attrib::HandleBind<nfs::attrib::Attrib_Gen_aivehicle_aivehicle>);
NFS_DIAGNOSTIC_CODE(0x00402bb0,
            nfs::attrib::HandleBind<nfs::attrib::Attrib_Gen_aivehicle_aivehicle>);
NFS_BIND_CODE(0x00402e10,
            nfs::attrib::HandleBind<nfs::attrib::Bind_402e10>);
NFS_DIAGNOSTIC_CODE(0x00402e10,
            nfs::attrib::HandleBind<nfs::attrib::Bind_402e10>);
NFS_BIND_CODE(0x00403a10,
            nfs::attrib::HandleBind<nfs::attrib::Bind_403a10>);
NFS_DIAGNOSTIC_CODE(0x00403a10,
            nfs::attrib::HandleBind<nfs::attrib::Bind_403a10>);
NFS_BIND_CODE(0x00407490,
            nfs::attrib::HandleBind<nfs::attrib::Bind_407490>);
NFS_DIAGNOSTIC_CODE(0x00407490,
            nfs::attrib::HandleBind<nfs::attrib::Bind_407490>);
NFS_BIND_CODE(0x00407510,
            nfs::attrib::HandleBind<nfs::attrib::Bind_407510>);
NFS_DIAGNOSTIC_CODE(0x00407510,
            nfs::attrib::HandleBind<nfs::attrib::Bind_407510>);
NFS_BIND_CODE(0x004075a0,
            nfs::attrib::HandleBind<nfs::attrib::Attrib_Gen_rigidbodyspecs_rigidbodyspecs>);
NFS_DIAGNOSTIC_CODE(0x004075a0,
            nfs::attrib::HandleBind<nfs::attrib::Attrib_Gen_rigidbodyspecs_rigidbodyspecs>);
NFS_BIND_CODE(0x00407630,
            nfs::attrib::HandleBind<nfs::attrib::Bind_407630>);
NFS_DIAGNOSTIC_CODE(0x00407630,
            nfs::attrib::HandleBind<nfs::attrib::Bind_407630>);
NFS_BIND_CODE(0x00407d50,
            nfs::attrib::HandleBind<nfs::attrib::Bind_407d50>);
NFS_DIAGNOSTIC_CODE(0x00407d50,
            nfs::attrib::HandleBind<nfs::attrib::Bind_407d50>);
NFS_BIND_CODE(0x004ab1c0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4ab1c0>);
NFS_DIAGNOSTIC_CODE(0x004ab1c0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4ab1c0>);
NFS_BIND_CODE(0x004ab2c0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4ab2c0>);
NFS_DIAGNOSTIC_CODE(0x004ab2c0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4ab2c0>);
NFS_BIND_CODE(0x004ab370,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4ab370>);
NFS_DIAGNOSTIC_CODE(0x004ab370,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4ab370>);
NFS_BIND_CODE(0x004ab5d0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4ab5d0>);
NFS_DIAGNOSTIC_CODE(0x004ab5d0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4ab5d0>);
NFS_BIND_CODE(0x004abcf0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4abcf0>);
NFS_DIAGNOSTIC_CODE(0x004abcf0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4abcf0>);
NFS_BIND_CODE(0x004d23f0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4d23f0>);
NFS_DIAGNOSTIC_CODE(0x004d23f0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4d23f0>);
NFS_BIND_CODE(0x004d5730,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4d5730>);
NFS_DIAGNOSTIC_CODE(0x004d5730,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4d5730>);
NFS_BIND_CODE(0x004d57f0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4d57f0>);
NFS_DIAGNOSTIC_CODE(0x004d57f0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4d57f0>);
NFS_BIND_CODE(0x004d5910,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4d5910>);
NFS_DIAGNOSTIC_CODE(0x004d5910,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4d5910>);
NFS_BIND_CODE(0x004dd1b0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4dd1b0>);
NFS_DIAGNOSTIC_CODE(0x004dd1b0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4dd1b0>);
NFS_BIND_CODE(0x004fd630,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4fd630>);
NFS_DIAGNOSTIC_CODE(0x004fd630,
            nfs::attrib::HandleBind<nfs::attrib::Bind_4fd630>);
NFS_BIND_CODE(0x004fd750,
            nfs::attrib::HandleBind<nfs::attrib::Attrib_Gen_emitterdata_emitterdata>);
NFS_DIAGNOSTIC_CODE(0x004fd750,
            nfs::attrib::HandleBind<nfs::attrib::Attrib_Gen_emitterdata_emitterdata>);
NFS_BIND_CODE(0x00564d80,
            nfs::attrib::HandleBind<nfs::attrib::Bind_564d80>);
NFS_DIAGNOSTIC_CODE(0x00564d80,
            nfs::attrib::HandleBind<nfs::attrib::Bind_564d80>);
NFS_BIND_CODE(0x00564e60,
            nfs::attrib::HandleBind<nfs::attrib::Bind_564e60>);
NFS_DIAGNOSTIC_CODE(0x00564e60,
            nfs::attrib::HandleBind<nfs::attrib::Bind_564e60>);
NFS_BIND_CODE(0x0056d270,
            nfs::attrib::HandleBind<nfs::attrib::Bind_56d270>);
NFS_DIAGNOSTIC_CODE(0x0056d270,
            nfs::attrib::HandleBind<nfs::attrib::Bind_56d270>);
NFS_BIND_CODE(0x005d9460,
            nfs::attrib::HandleBind<nfs::attrib::Bind_5d9460>);
NFS_DIAGNOSTIC_CODE(0x005d9460,
            nfs::attrib::HandleBind<nfs::attrib::Bind_5d9460>);
NFS_BIND_CODE(0x006698a0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_6698a0>);
NFS_DIAGNOSTIC_CODE(0x006698a0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_6698a0>);
NFS_BIND_CODE(0x0066b970,
            nfs::attrib::HandleBind<nfs::attrib::Bind_66b970>);
NFS_DIAGNOSTIC_CODE(0x0066b970,
            nfs::attrib::HandleBind<nfs::attrib::Bind_66b970>);
NFS_BIND_CODE(0x0066ba60,
            nfs::attrib::HandleBind<nfs::attrib::Bind_66ba60>);
NFS_DIAGNOSTIC_CODE(0x0066ba60,
            nfs::attrib::HandleBind<nfs::attrib::Bind_66ba60>);
NFS_BIND_CODE(0x0068b0f0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_68b0f0>);
NFS_DIAGNOSTIC_CODE(0x0068b0f0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_68b0f0>);
NFS_BIND_CODE(0x006fe680,
            nfs::attrib::HandleBind<nfs::attrib::Bind_6fe680>);
NFS_DIAGNOSTIC_CODE(0x006fe680,
            nfs::attrib::HandleBind<nfs::attrib::Bind_6fe680>);
NFS_BIND_CODE(0x006fe980,
            nfs::attrib::HandleBind<nfs::attrib::Bind_6fe980>);
NFS_DIAGNOSTIC_CODE(0x006fe980,
            nfs::attrib::HandleBind<nfs::attrib::Bind_6fe980>);
NFS_BIND_CODE(0x007327e0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_7327e0>);
NFS_DIAGNOSTIC_CODE(0x007327e0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_7327e0>);
NFS_BIND_CODE(0x00736da0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_736da0>);
NFS_DIAGNOSTIC_CODE(0x00736da0,
            nfs::attrib::HandleBind<nfs::attrib::Bind_736da0>);
NFS_BIND_CODE(0x00768570,
            nfs::attrib::HandleBind<nfs::attrib::Bind_768570>);
NFS_DIAGNOSTIC_CODE(0x00768570,
            nfs::attrib::HandleBind<nfs::attrib::Bind_768570>);

NFS_BIND_CODE(0x00410320,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_410320>);
NFS_DIAGNOSTIC_CODE(0x00410320,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_410320>);
NFS_BIND_CODE(0x00410460,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_410460>);
NFS_DIAGNOSTIC_CODE(0x00410460,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_410460>);
NFS_BIND_CODE(0x00470730,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_470730>);
NFS_DIAGNOSTIC_CODE(0x00470730,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_470730>);
NFS_BIND_CODE(0x004707e0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_4707e0>);
NFS_DIAGNOSTIC_CODE(0x004707e0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_4707e0>);
NFS_BIND_CODE(0x004b8a10,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_4b8a10>);
NFS_DIAGNOSTIC_CODE(0x004b8a10,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_4b8a10>);
NFS_BIND_CODE(0x004e4ea0, nfs::attrib::CollectionHandle::BindPhysicsVehicle);
NFS_DIAGNOSTIC_CODE(0x004e4ea0, nfs::attrib::CollectionHandle::BindPhysicsVehicle);
NFS_BIND_CODE(0x004e4f20,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_4e4f20>);
NFS_DIAGNOSTIC_CODE(0x004e4f20,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_4e4f20>);
NFS_BIND_CODE(0x004e6b40,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_4e6b40>);
NFS_DIAGNOSTIC_CODE(0x004e6b40,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_4e6b40>);
NFS_BIND_CODE(0x005025c0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_5025c0>);
NFS_DIAGNOSTIC_CODE(0x005025c0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_5025c0>);
NFS_BIND_CODE(0x00580660,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_580660>);
NFS_DIAGNOSTIC_CODE(0x00580660,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_580660>);
NFS_BIND_CODE(0x005e2650,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_5e2650>);
NFS_DIAGNOSTIC_CODE(0x005e2650,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_5e2650>);
NFS_BIND_CODE(0x006708b0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_6708b0>);
NFS_DIAGNOSTIC_CODE(0x006708b0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_6708b0>);
NFS_BIND_CODE(0x00670930,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_670930>);
NFS_DIAGNOSTIC_CODE(0x00670930,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_670930>);
NFS_BIND_CODE(0x00696320,
            nfs::attrib::HandleBindByKey<nfs::attrib::Attrib_Gen_chopperspecs_chopperspecs>);
NFS_DIAGNOSTIC_CODE(0x00696320,
            nfs::attrib::HandleBindByKey<nfs::attrib::Attrib_Gen_chopperspecs_chopperspecs>);
NFS_BIND_CODE(0x006963d0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Attrib_Gen_damagespecs_damagespecs>);
NFS_DIAGNOSTIC_CODE(0x006963d0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Attrib_Gen_damagespecs_damagespecs>);
NFS_BIND_CODE(0x00696480,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_696480>);
NFS_DIAGNOSTIC_CODE(0x00696480,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_696480>);
NFS_BIND_CODE(0x00696530,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_696530>);
NFS_DIAGNOSTIC_CODE(0x00696530,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_696530>);
NFS_BIND_CODE(0x006965e0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Attrib_Gen_brakes_brakes>);
NFS_DIAGNOSTIC_CODE(0x006965e0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Attrib_Gen_brakes_brakes>);
NFS_BIND_CODE(0x00696690,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_696690>);
NFS_DIAGNOSTIC_CODE(0x00696690,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_696690>);
NFS_BIND_CODE(0x00696740,
            nfs::attrib::HandleBindByKey<nfs::attrib::Attrib_Gen_transmission_transmission>);
NFS_DIAGNOSTIC_CODE(0x00696740,
            nfs::attrib::HandleBindByKey<nfs::attrib::Attrib_Gen_transmission_transmission>);
NFS_BIND_CODE(0x006967f0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_6967f0>);
NFS_DIAGNOSTIC_CODE(0x006967f0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_6967f0>);
NFS_BIND_CODE(0x006968a0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_6968a0>);
NFS_DIAGNOSTIC_CODE(0x006968a0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_6968a0>);
NFS_BIND_CODE(0x006d27c0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_6d27c0>);
NFS_DIAGNOSTIC_CODE(0x006d27c0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_6d27c0>);
NFS_BIND_CODE(0x006ecb90,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_6ecb90>);
NFS_DIAGNOSTIC_CODE(0x006ecb90,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_6ecb90>);
NFS_BIND_CODE(0x006ecc10,
            nfs::attrib::HandleBindByKey<nfs::attrib::Attrib_Gen_controller_controller>);
NFS_DIAGNOSTIC_CODE(0x006ecc10,
            nfs::attrib::HandleBindByKey<nfs::attrib::Attrib_Gen_controller_controller>);
NFS_BIND_CODE(0x00744890,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_744890>);
NFS_DIAGNOSTIC_CODE(0x00744890,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_744890>);
NFS_BIND_CODE(0x0074b810,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_74b810>);
NFS_DIAGNOSTIC_CODE(0x0074b810,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_74b810>);
NFS_BIND_CODE(0x00770cf0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_770cf0>);
NFS_DIAGNOSTIC_CODE(0x00770cf0,
            nfs::attrib::HandleBindByKey<nfs::attrib::Lookup_770cf0>);

NFS_BIND_CODE(0x004aac20, nfs::attrib::ValueCount<0xc15856df>);
NFS_DIAGNOSTIC_CODE(0x004aac20, nfs::attrib::ValueCount<0xc15856df>);
NFS_BIND_CODE(0x004aaca0, nfs::attrib::ValueCount<0xdadb5580>);
NFS_DIAGNOSTIC_CODE(0x004aaca0, nfs::attrib::ValueCount<0xdadb5580>);
NFS_BIND_CODE(0x004aad20, nfs::attrib::ValueCount<0xc9218f8c>);
NFS_DIAGNOSTIC_CODE(0x004aad20, nfs::attrib::ValueCount<0xc9218f8c>);
NFS_BIND_CODE(0x004aada0, nfs::attrib::ValueCount<0xefbca3c9>);
NFS_DIAGNOSTIC_CODE(0x004aada0, nfs::attrib::ValueCount<0xefbca3c9>);
NFS_BIND_CODE(0x004ab680, nfs::attrib::ValueCount<0x09925106>);
NFS_DIAGNOSTIC_CODE(0x004ab680, nfs::attrib::ValueCount<0x09925106>);
NFS_BIND_CODE(0x004abe60, nfs::attrib::ValueCount<0x4166fa80>);
NFS_DIAGNOSTIC_CODE(0x004abe60, nfs::attrib::ValueCount<0x4166fa80>);
NFS_BIND_CODE(0x004ad280, nfs::attrib::ValueCount<0xf2d90101>);
NFS_DIAGNOSTIC_CODE(0x004ad280, nfs::attrib::ValueCount<0xf2d90101>);
NFS_BIND_CODE(0x004d1f20, nfs::attrib::ValueCount<0xa311c644>);
NFS_DIAGNOSTIC_CODE(0x004d1f20, nfs::attrib::ValueCount<0xa311c644>);
NFS_BIND_CODE(0x004d21f0, nfs::attrib::ValueCount<0x50eab0e6>);
NFS_DIAGNOSTIC_CODE(0x004d21f0, nfs::attrib::ValueCount<0x50eab0e6>);
NFS_BIND_CODE(0x004d22b0, nfs::attrib::ValueCount<0x8ae8bee0>);
NFS_DIAGNOSTIC_CODE(0x004d22b0, nfs::attrib::ValueCount<0x8ae8bee0>);
NFS_BIND_CODE(0x004d2370, nfs::attrib::ValueCount<0x0e9bfb66>);
NFS_DIAGNOSTIC_CODE(0x004d2370, nfs::attrib::ValueCount<0x0e9bfb66>);
NFS_BIND_CODE(0x004d2530, nfs::attrib::ValueCount<0xee501c6a>);
NFS_DIAGNOSTIC_CODE(0x004d2530, nfs::attrib::ValueCount<0xee501c6a>);
NFS_BIND_CODE(0x00511330, nfs::attrib::ValueCount<0xf9a7d5f7>);
NFS_DIAGNOSTIC_CODE(0x00511330, nfs::attrib::ValueCount<0xf9a7d5f7>);
NFS_BIND_CODE(0x005113b0, nfs::attrib::ValueCount<0xb54d4a41>);
NFS_DIAGNOSTIC_CODE(0x005113b0, nfs::attrib::ValueCount<0xb54d4a41>);
NFS_BIND_CODE(0x00564f10, nfs::attrib::ValueCount<0x737714de>);
NFS_DIAGNOSTIC_CODE(0x00564f10, nfs::attrib::ValueCount<0x737714de>);
NFS_BIND_CODE(0x0056d1b0, nfs::attrib::ValueCount<0x1002ea65>);
NFS_DIAGNOSTIC_CODE(0x0056d1b0, nfs::attrib::ValueCount<0x1002ea65>);
NFS_BIND_CODE(0x005d97a0, nfs::attrib::ValueCount<0xd5a174aa>);
NFS_DIAGNOSTIC_CODE(0x005d97a0, nfs::attrib::ValueCount<0xd5a174aa>);
NFS_BIND_CODE(0x005d9ab0, nfs::attrib::ValueCount<0x916e0e78>);
NFS_DIAGNOSTIC_CODE(0x005d9ab0, nfs::attrib::ValueCount<0x916e0e78>);
NFS_BIND_CODE(0x005d9c80, nfs::attrib::ValueCount<0x56e1436d>);
NFS_DIAGNOSTIC_CODE(0x005d9c80, nfs::attrib::ValueCount<0x56e1436d>);
NFS_BIND_CODE(0x005da0f0, nfs::attrib::ValueCount<0x5839fa1a>);
NFS_DIAGNOSTIC_CODE(0x005da0f0, nfs::attrib::ValueCount<0x5839fa1a>);
NFS_BIND_CODE(0x005da7a0, nfs::attrib::ValueCount<0xa7ef40ef>);
NFS_DIAGNOSTIC_CODE(0x005da7a0, nfs::attrib::ValueCount<0xa7ef40ef>);
NFS_BIND_CODE(0x00603b50, nfs::attrib::ValueCount<0x50104d90>);
NFS_DIAGNOSTIC_CODE(0x00603b50, nfs::attrib::ValueCount<0x50104d90>);
NFS_BIND_CODE(0x00603bd0, nfs::attrib::ValueCount<0x822179d1>);
NFS_DIAGNOSTIC_CODE(0x00603bd0, nfs::attrib::ValueCount<0x822179d1>);
NFS_BIND_CODE(0x00603c50, nfs::attrib::ValueCount<0xfc8995c8>);
NFS_DIAGNOSTIC_CODE(0x00603c50, nfs::attrib::ValueCount<0xfc8995c8>);
NFS_BIND_CODE(0x006688f0, nfs::attrib::ValueCount<0x104e9d16>);
NFS_DIAGNOSTIC_CODE(0x006688f0, nfs::attrib::ValueCount<0x104e9d16>);
NFS_BIND_CODE(0x00669a10, nfs::attrib::ValueCount<0xda5f19f9>);
NFS_DIAGNOSTIC_CODE(0x00669a10, nfs::attrib::ValueCount<0xda5f19f9>);
NFS_BIND_CODE(0x006e84a0, nfs::attrib::ValueCount<0x0dfc2418>);
NFS_DIAGNOSTIC_CODE(0x006e84a0, nfs::attrib::ValueCount<0x0dfc2418>);
NFS_BIND_CODE(0x006fe0f0, nfs::attrib::ValueCount<0xc8c5d475>);
NFS_DIAGNOSTIC_CODE(0x006fe0f0, nfs::attrib::ValueCount<0xc8c5d475>);
NFS_BIND_CODE(0x006fe330, nfs::attrib::ValueCount<0x4710d6d5>);
NFS_DIAGNOSTIC_CODE(0x006fe330, nfs::attrib::ValueCount<0x4710d6d5>);

// Bare-jmp thunks onto instantiations above: same body, new address.
NFS_BIND_CODE(0x005dcf60, nfs::attrib::ValueCount<0xd5a174aa>);
NFS_DIAGNOSTIC_CODE(0x005dcf60, nfs::attrib::ValueCount<0xd5a174aa>);
NFS_BIND_CODE(0x005dcf70, nfs::attrib::ValueCount<0xa7ef40ef>);
NFS_DIAGNOSTIC_CODE(0x005dcf70, nfs::attrib::ValueCount<0xa7ef40ef>);

// Batch 20.
NFS_BIND_CODE(0x00402c80, nfs::attrib::ValueCount<0x489212da>);
NFS_DIAGNOSTIC_CODE(0x00402c80, nfs::attrib::ValueCount<0x489212da>);
NFS_BIND_CODE(0x00402fb0, nfs::attrib::ValueCount<0x5c2a7972>);
NFS_DIAGNOSTIC_CODE(0x00402fb0, nfs::attrib::ValueCount<0x5c2a7972>);
NFS_BIND_CODE(0x00403580, nfs::attrib::ValueCount<0x3c6dbcb3>);
NFS_DIAGNOSTIC_CODE(0x00403580, nfs::attrib::ValueCount<0x3c6dbcb3>);
NFS_BIND_CODE(0x00403600, nfs::attrib::ValueCount<0xa73c3512>);
NFS_DIAGNOSTIC_CODE(0x00403600, nfs::attrib::ValueCount<0xa73c3512>);
NFS_BIND_CODE(0x00403680, nfs::attrib::ValueCount<0xebd53935>);
NFS_DIAGNOSTIC_CODE(0x00403680, nfs::attrib::ValueCount<0xebd53935>);
NFS_BIND_CODE(0x00403b70, nfs::attrib::ValueCount<0x94e3c795>);
NFS_DIAGNOSTIC_CODE(0x00403b70, nfs::attrib::ValueCount<0x94e3c795>);
NFS_BIND_CODE(0x005d95a0, nfs::attrib::ValueCount<0xf380286b>);
NFS_DIAGNOSTIC_CODE(0x005d95a0, nfs::attrib::ValueCount<0xf380286b>);
NFS_BIND_CODE(0x005d96a0, nfs::attrib::ValueCount<0xbaf89280>);
NFS_DIAGNOSTIC_CODE(0x005d96a0, nfs::attrib::ValueCount<0xbaf89280>);
NFS_BIND_CODE(0x005d9ee0, nfs::attrib::ValueCount<0xb671abb6>);
NFS_DIAGNOSTIC_CODE(0x005d9ee0, nfs::attrib::ValueCount<0xb671abb6>);
NFS_BIND_CODE(0x005da520, nfs::attrib::ValueCount<0x7b6d296e>);
NFS_DIAGNOSTIC_CODE(0x005da520, nfs::attrib::ValueCount<0x7b6d296e>);
NFS_BIND_CODE(0x00402db0,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_402db0>);
NFS_DIAGNOSTIC_CODE(0x00402db0,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_402db0>);
NFS_BIND_CODE(0x00403c30,
            nfs::attrib::CollectionHandle::CopyPhysicsVehicle);
NFS_DIAGNOSTIC_CODE(0x00403c30,
            nfs::attrib::CollectionHandle::CopyPhysicsVehicle);
NFS_BIND_CODE(0x00407cc0,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_407cc0>);
NFS_DIAGNOSTIC_CODE(0x00407cc0,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_407cc0>);
NFS_BIND_CODE(0x004aa9b0,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_4aa9b0>);
NFS_DIAGNOSTIC_CODE(0x004aa9b0,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_4aa9b0>);
NFS_BIND_CODE(0x00669910,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_669910>);
NFS_DIAGNOSTIC_CODE(0x00669910,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_669910>);
NFS_BIND_CODE(0x0068a6d0,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_68a6d0>);
NFS_DIAGNOSTIC_CODE(0x0068a6d0,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_68a6d0>);
NFS_BIND_CODE(0x006fe4b0,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_6fe4b0>);
NFS_DIAGNOSTIC_CODE(0x006fe4b0,
            nfs::attrib::HandleBindCopy<nfs::attrib::Copy_6fe4b0>);
NFS_BIND_CODE(0x00674d20,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_670930>);
NFS_DIAGNOSTIC_CODE(0x00674d20,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_670930>);
NFS_BIND_CODE(0x006a5280,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_4e4ea0>);
NFS_DIAGNOSTIC_CODE(0x006a5280,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_4e4ea0>);
NFS_BIND_CODE(0x006a52f0,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Attrib_Gen_chopperspecs_chopperspecs>);
NFS_DIAGNOSTIC_CODE(0x006a52f0,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Attrib_Gen_chopperspecs_chopperspecs>);
NFS_BIND_CODE(0x006a5360,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Attrib_Gen_damagespecs_damagespecs>);
NFS_DIAGNOSTIC_CODE(0x006a5360,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Attrib_Gen_damagespecs_damagespecs>);
NFS_BIND_CODE(0x006a53d0,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_696480>);
NFS_DIAGNOSTIC_CODE(0x006a53d0,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_696480>);
NFS_BIND_CODE(0x006a5440,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_696530>);
NFS_DIAGNOSTIC_CODE(0x006a5440,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_696530>);
NFS_BIND_CODE(0x006a54b0,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Attrib_Gen_brakes_brakes>);
NFS_DIAGNOSTIC_CODE(0x006a54b0,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Attrib_Gen_brakes_brakes>);
NFS_BIND_CODE(0x006a5520,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_696690>);
NFS_DIAGNOSTIC_CODE(0x006a5520,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_696690>);
NFS_BIND_CODE(0x006a5590,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Attrib_Gen_transmission_transmission>);
NFS_DIAGNOSTIC_CODE(0x006a5590,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Attrib_Gen_transmission_transmission>);
NFS_BIND_CODE(0x006a5600,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_6967f0>);
NFS_DIAGNOSTIC_CODE(0x006a5600,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_6967f0>);
NFS_BIND_CODE(0x006a5670,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_6968a0>);
NFS_DIAGNOSTIC_CODE(0x006a5670,
            nfs::attrib::HandleBindByKeyOrDefault<nfs::attrib::Lookup_6968a0>);
