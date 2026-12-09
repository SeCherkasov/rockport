#include "game/array/wordvector.h"

#include <cstddef>
#include "core/hook.h"
#include "core/original.h"

// 0x0041AE50 / 0x0041AE90 / 0x0041AF30 -- a vector of four-byte words with
// its whole policy behind a vtable.
//
// The object is four words: the vtable, the data pointer, the capacity and
// the count. The count is SIGNED -- the copy loop in Reserve runs on jle/jl
// -- while the entry check in Reserve and the room check in Add are unsigned
// (jbe/jb); both signednesses are kept exactly.
//
// The policy calls, in the order the original makes them: PreGrow(wanted) at
// +0x14 BEFORE the old fields are read (it may change them and the original
// honours that by reloading), Allocate(wanted, 0x10) at +0x04, and
// Release(old_data, old_cap) at +0x08 -- but only when there was an old
// array and the allocator did not hand the same block back. Slot +0x0C
// supplies a raw capacity word; its concrete policy follows the published vtable.
//
// Add skips the data store when the computed slot is null and still increases
// the count. Reserve retains conditional recursive growth and fresh policy fields.

namespace nfs::array {
namespace wordvecdetail {

struct WordVec;
using AllocFn   = unsigned* NFS_THISCALL(WordVec*, unsigned, unsigned);
using ReleaseFn = void      NFS_THISCALL(WordVec*, unsigned*, unsigned);
using GrownFn   = unsigned  NFS_THISCALL(WordVec*, unsigned);
using PreGrowFn = void      NFS_THISCALL(WordVec*, unsigned);

struct WordVecVtbl {
    void*      slot0;     // +0x00, never called from here
    AllocFn*   allocate;  // +0x04  (wanted, 0x10)
    ReleaseFn* release;   // +0x08  (old_data, old_cap)
    GrownFn*   grown;     // +0x0C  (wanted) -> new capacity
    void*      slot4;     // +0x10, never called from here
    PreGrowFn* pre_grow;  // +0x14  (wanted), purpose not read here
};

struct WordVec {
    WordVecVtbl* vtbl;      // +0x00
    unsigned*    data;      // +0x04
    unsigned     capacity;  // +0x08
    int          count;     // +0x0C, signed: the copy loop is jle/jl
};

// data + count*4 exactly as the original's lea, so a null data with a zero
// count gives the null the slot check looks for.
inline unsigned* Slot(const WordVec* self) {
    return reinterpret_cast<unsigned*>(
        reinterpret_cast<unsigned>(self->data) +
        static_cast<unsigned>(self->count) * 4u);
}

}  // namespace wordvecdetail

using wordvecdetail::WordVec;

// 0x0041AE50. The argument is a POINTER to the word, not the word.
void NFS_THISCALL WordVecAdd(WordVec* self, [[maybe_unused]] const unsigned* value) {
    // Preserve raw pointer reads, publication order and physical GPR/flag replies.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push esi\n\t"
        "mov esi,ecx\n\t"
        "mov eax,DWORD PTR [esi+0xc]\n\t"
        "cmp eax,DWORD PTR [esi+0x8]\n\t"
        "jb .Lwordadd_slot_%=\n\t"
        "mov edx,DWORD PTR [esi]\n\t"
        "inc eax\n\t"
        "push eax\n\t"
        "mov ecx,esi\n\t"
        "call DWORD PTR [edx+0xc]\n\t"
        "push eax\n\t"
        "mov ecx,esi\n\t"
        "call " NFS_ASM_CODE(4304528) "\n\t"
        ".Lwordadd_slot_%=:\n\t"
        "mov eax,DWORD PTR [esi+0xc]\n\t"
        "mov ecx,DWORD PTR [esi+0x4]\n\t"
        "lea eax,[ecx+eax*4]\n\t"
        "test eax,eax\n\t"
        "je .Lwordadd_count_%=\n\t"
        "mov edx,DWORD PTR [esp+0x8]\n\t"
        "mov ecx,DWORD PTR [edx]\n\t"
        "mov DWORD PTR [eax],ecx\n\t"
        ".Lwordadd_count_%=:\n\t"
        "inc DWORD PTR [esi+0xc]\n\t"
        "pop esi\n\t"
        "ret 0x4\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

// 0x0041AE90.
void NFS_THISCALL WordVecReserve(WordVec* self, [[maybe_unused]] unsigned wanted) {
    // Keep the original raw formal slot, publication order and physical replies.
    __asm__ volatile(
        ".intel_syntax noprefix\n\t"
        "push esi\n\t"
        "mov esi,ecx\n\t"
        "mov eax,DWORD PTR [esi+0x8]\n\t"
        "push edi\n\t"
        "mov edi,DWORD PTR [esp+0xc]\n\t"
        "cmp edi,eax\n\t"
        "jbe .Lfilldep_478e4a_%=\n\t"
        "mov eax,DWORD PTR [esi]\n\t"
        "push ebx\n\t"
        "push ebp\n\t"
        "push edi\n\t"
        "call DWORD PTR [eax+0x14]\n\t"
        "mov ecx,DWORD PTR [esi+0x8]\n\t"
        "mov edx,DWORD PTR [esi]\n\t"
        "mov ebx,DWORD PTR [esi+0x4]\n\t"
        "mov ebp,DWORD PTR [esi+0xc]\n\t"
        "push 0x10\n\t"
        "mov DWORD PTR [esp+0x18],ecx\n\t"
        "push edi\n\t"
        "mov ecx,esi\n\t"
        "call DWORD PTR [edx+0x4]\n\t"
        "cmp ebx,eax\n\t"
        "mov DWORD PTR [esi+0x4],eax\n\t"
        "mov DWORD PTR [esi+0x8],edi\n\t"
        "je .Lfilldep_478e48_%=\n\t"
        "xor edi,edi\n\t"
        "test ebp,ebp\n\t"
        "mov DWORD PTR [esi+0xc],0x0\n\t"
        "jle .Lfilldep_478e37_%=\n\t"
        "lea esp,[esp+0x0]\n\t"
        ".Lfilldep_478e00_%=:\n\t"
        "mov eax,DWORD PTR [esi+0xc]\n\t"
        "cmp eax,DWORD PTR [esi+0x8]\n\t"
        "jb .Lfilldep_478e19_%=\n\t"
        "mov edx,DWORD PTR [esi]\n\t"
        "inc eax\n\t"
        "push eax\n\t"
        "mov ecx,esi\n\t"
        "call DWORD PTR [edx+0xc]\n\t"
        "push eax\n\t"
        "mov ecx,esi\n\t"
        "call " NFS_ASM_CODE(4689328) "\n\t"
        ".Lfilldep_478e19_%=:\n\t"
        "mov eax,DWORD PTR [esi+0xc]\n\t"
        "mov ecx,DWORD PTR [esi+0x4]\n\t"
        "lea eax,[ecx+eax*4]\n\t"
        "test eax,eax\n\t"
        "je .Lfilldep_478e2b_%=\n\t"
        "mov edx,DWORD PTR [ebx+edi*4]\n\t"
        "mov DWORD PTR [eax],edx\n\t"
        ".Lfilldep_478e2b_%=:\n\t"
        "mov edx,DWORD PTR [esi+0xc]\n\t"
        "inc edx\n\t"
        "inc edi\n\t"
        "cmp edi,ebp\n\t"
        "mov DWORD PTR [esi+0xc],edx\n\t"
        "jl .Lfilldep_478e00_%=\n\t"
        ".Lfilldep_478e37_%=:\n\t"
        "test ebx,ebx\n\t"
        "je .Lfilldep_478e48_%=\n\t"
        "mov ecx,DWORD PTR [esp+0x14]\n\t"
        "mov eax,DWORD PTR [esi]\n\t"
        "push ecx\n\t"
        "push ebx\n\t"
        "mov ecx,esi\n\t"
        "call DWORD PTR [eax+0x8]\n\t"
        ".Lfilldep_478e48_%=:\n\t"
        "pop ebp\n\t"
        "pop ebx\n\t"
        ".Lfilldep_478e4a_%=:\n\t"
        "pop edi\n\t"
        "pop esi\n\t"
        "ret 0x4\n\t"
        ".att_syntax prefix"
        : "+c"(self)
        :
        : "eax", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    __builtin_unreachable();
}

namespace {

static_assert(offsetof(WordVec, capacity) == 0x08);

// Native growth-policy slots return max(requested, capacity + ceil(capacity / 2)).
// Keep unsigned wraparound, the final comparison, ECX=requested and ret 4.
__attribute__((naked, noipa)) unsigned NFS_THISCALL WordVecGrowthTarget(
    WordVec*, unsigned) {
    asm volatile(
        "movl 8(%%ecx),%%ecx\n\t"
        "leal 1(%%ecx),%%eax\n\t"
        "shrl $1,%%eax\n\taddl %%ecx,%%eax\n\t"
        "movl 4(%%esp),%%ecx\n\tcmpl %%eax,%%ecx\n\tjbe 1f\n\t"
        "movl %%ecx,%%eax\n\t1: ret $4"
        ::: "memory", "cc");
}

}  // namespace
}  // namespace nfs::array

NFS_BIND_CODE(0x0041ae50, nfs::array::WordVecAdd);
NFS_DIAGNOSTIC_CODE(0x0041ae50, nfs::array::WordVecAdd);
NFS_BIND_CODE(0x0041ae90, nfs::array::WordVecReserve);
NFS_DIAGNOSTIC_CODE(0x0041ae90, nfs::array::WordVecReserve);
NFS_BIND_CODE(0x0041bc70, nfs::array::WordVecReserve);
NFS_DIAGNOSTIC_CODE(0x0041bc70, nfs::array::WordVecReserve);
NFS_BIND_CODE(0x0041d820, nfs::array::WordVecReserve);
NFS_DIAGNOSTIC_CODE(0x0041d820, nfs::array::WordVecReserve);
NFS_BIND_CODE(0x0041d8c0, nfs::array::WordVecReserve);
NFS_DIAGNOSTIC_CODE(0x0041d8c0, nfs::array::WordVecReserve);
NFS_BIND_CODE(0x0041d960, nfs::array::WordVecReserve);
NFS_DIAGNOSTIC_CODE(0x0041d960, nfs::array::WordVecReserve);
NFS_BIND_CODE(0x00478db0, nfs::array::WordVecReserve);
NFS_DIAGNOSTIC_CODE(0x00478db0, nfs::array::WordVecReserve);
NFS_BIND_CODE(0x004792a0, nfs::array::WordVecReserve);
NFS_DIAGNOSTIC_CODE(0x004792a0, nfs::array::WordVecReserve);
NFS_BIND_CODE(0x0058b900, nfs::array::WordVecReserve);
NFS_DIAGNOSTIC_CODE(0x0058b900, nfs::array::WordVecReserve);

NFS_BIND_CODE(0x0041af30, nfs::array::WordVecGrowthTarget);
NFS_DIAGNOSTIC_CODE(0x0041af30, nfs::array::WordVecGrowthTarget);
NFS_BIND_CODE(0x0041b2c0, nfs::array::WordVecGrowthTarget);
NFS_DIAGNOSTIC_CODE(0x0041b2c0, nfs::array::WordVecGrowthTarget);
NFS_BIND_CODE(0x0041b390, nfs::array::WordVecGrowthTarget);
NFS_DIAGNOSTIC_CODE(0x0041b390, nfs::array::WordVecGrowthTarget);
NFS_BIND_CODE(0x00478b10, nfs::array::WordVecGrowthTarget);
NFS_DIAGNOSTIC_CODE(0x00478b10, nfs::array::WordVecGrowthTarget);
