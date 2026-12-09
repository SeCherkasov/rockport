#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/hash.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/x87.h"

namespace nfs::race {
}  // namespace nfs::race



namespace nfs::ai {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x005EDB50, 102 bytes. Adds one to a tracked value: the record for the
// name's key (0x454640, 0x5EC420 on the tree at +0x98) passes its value
// (+0x14) plus 1.0, rounded to a float, to 0x5EDA20, or 1.0 when it holds
// the unset -1.0. Thiscall, one stack word, `ret 0x4`.
__attribute__((naked)) void NFS_THISCALL IncValue_5edb50(void* self, const char* name) {
    asm volatile(
        ".intel_syntax noprefix\n\t"
        "push ecx\n\t"
        "push esi\n\t"
        "push edi\n\t"
        "mov edi,DWORD PTR [esp+0x10]\n\t"
        "push edi\n\t"
        "mov esi,ecx\n\t"
        NFS_ASM_CALL_ATTRIB_KEY_HASH
        "add esp,0x4\n\t"
        "mov DWORD PTR [esp+0x10],eax\n\t"
        "lea eax,[esp+0x10]\n\t"
        "push eax\n\t"
        "lea ecx,[esp+0xc]\n\t"
        "push ecx\n\t"
        "lea ecx,[esi+0x98]\n\t"
        "call " NFS_ASM_CODE(6210592) "\n\t"
        "mov eax,DWORD PTR [esp+0x8]\n\t"
        "cmp DWORD PTR [eax+0x14],0xbf800000\n\t"
        "jne inc_value_sum\n\t"
        "push 0x3f800000\n\t"
        "mov ecx,esi\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6216224) "\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "pop ecx\n\t"
        "ret 0x4\n\t"
        "inc_value_sum:\n\t"
        "fld DWORD PTR [eax+0x14]\n\t"
        "push ecx\n\t"
        "fadd DWORD PTR [" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "]\n\t"
        "mov ecx,esi\n\t"
        "fstp DWORD PTR [esp]\n\t"
        "push edi\n\t"
        "call " NFS_ASM_CODE(6216224) "\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "pop ecx\n\t"
        "ret 0x4\n\t"
        ".att_syntax prefix"
        : : [attrib_hash] "i"(&::nfs::HashString) : "memory");
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x005edb50, nfs::ai::IncValue_5edb50);
NFS_DIAGNOSTIC_CODE(0x005edb50, nfs::ai::IncValue_5edb50);
