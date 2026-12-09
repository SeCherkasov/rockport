#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape5 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The same, with the two arguments read the other way round and so handed on
// in the order they came.
template <unsigned First, unsigned Target>
unsigned NFS_THISCALL LeadWithConstKept(void* self, void* a, void* b) {
    return CodeAt<unsigned NFS_THISCALL(void*, unsigned, void*, void*)>(
        Target)(self, First, a, b);
}

template <>
unsigned NFS_THISCALL LeadWithConstKept<0u, 0x00786750u>(
                                      [[maybe_unused]] void* self,
                                      [[maybe_unused]] void* a,
                                      [[maybe_unused]] void* b) {
    // This sole registered instance forwards the two true argument words
    // and relays the callee's full physical reply and flags through RET 8.
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "mov eax,DWORD PTR [esp+0x8]\n\t"
        "mov edx,DWORD PTR [esp+0x4]\n\t"
        "push eax\n\t"
        "push edx\n\t"
        "push 0x0\n\t"
        "call " NFS_ASM_CODE(7890768) "\n\t"  // 0x00786750
        "ret 0x8\n\t"
        ".att_syntax prefix"
        :
        :
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// The field is written and the object is handed on with nothing else. The call
// takes no stack argument of its own, which is why nothing is taken off after.
template <unsigned Field, unsigned Target>
unsigned NFS_THISCALL SetThenCall(void* self, void* value) {
    At<void*>(self, Field) = value;
    return CodeAt<unsigned NFS_THISCALL(void*)>(Target)(self);
}

}  // namespace nfs::shape5

namespace {

NFS_BIND_CODE(0x0076f480, nfs::shape5::SetThenCall<0x84u, 0x76f3d0u>);
NFS_DIAGNOSTIC_CODE(0x0076f480, nfs::shape5::SetThenCall<0x84u, 0x76f3d0u>);
NFS_BIND_CODE(0x00789190, nfs::shape5::LeadWithConstKept<0x0u, 0x786750u>);
NFS_DIAGNOSTIC_CODE(0x00789190, nfs::shape5::LeadWithConstKept<0x0u, 0x786750u>);

}  // namespace
