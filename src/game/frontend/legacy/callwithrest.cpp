#include "core/hook.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/location.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

namespace nfs::shape12 {

// A part of the object is set going from a global. The object arrives in eax,
// which is what `regparm(3)` spells here and nothing else does.
//
// 0x0083D010 takes two more arguments in registers the convention calls ours
// to keep: the object itself in esi, which it reads at `mov eax,[esi+4]`, and
// a zero in edi, which it reads at `test edi,edi` -- neither is ever written
// there. All thirteen of its callers set both immediately before the call, and
// the four this shape stands in for do it identically: `mov esi,eax` for the
// object and `xor edi,edi` for the flag, with only the global differing.
//
// So this cannot be a call through OriginalAt: no signature we can declare
// carries esi or edi. What follows is the original's own body, register for
// register. An earlier reading of it had `xor edi,edi` as a use of edi after
// the call and dropped it; the instruction stands before the call, not after.
template <auto Global>
__attribute__((naked)) unsigned NFS_REGPARM3 InitFromGlobal(void*) {
    // On entry eax is the object. After the two pushes: [esp] = edi,
    // [esp+4] = esi, [esp+8] = the return address, and nothing else -- the
    // shape takes no stack arguments, so the original ends on a bare `ret`.
    __asm__ volatile("push %%esi\n\t"
                     "push %%edi\n\t"
                     "mov %%eax, %%esi\n\t"
                     "xor %%edi, %%edi\n\t"
                     "mov $%c0" ", %%eax\n\t"
                     "pushl (%%eax)\n\t"
                     "lea 0x2c(%%esi), %%eax\n\t"
                     "push %%eax\n\t"
                     "mov $" NFS_ASM_CODE(8638480) ", %%eax\n\t"  // 0x0083D010
                     "call *%%eax\n\t"
                     "lea 0x8(%%esp), %%esp\n\t"
                     "pop %%edi\n\t"
                     "pop %%esi\n\t"
                     "ret"
                     :: "i"(Global.Immediate()));
    __builtin_unreachable();
}

// Four arguments go on and behind them the address of the fifth slot -- that
// is, of whatever else the caller pushed. The original takes it with `lea
// [esp+0x14]`, which on cdecl is exactly where the varargs of this frame begin,
// so the shape is written variadic and the address comes from va_start.
template <unsigned Target>
unsigned CallWithRest(void* a, void* b, void* c, void* d, ...) {
    __builtin_va_list rest;
    __builtin_va_start(rest, d);
    unsigned answer = CodeAt<unsigned(void*, void*, void*, void*, void*)>(
        Target)(a, b, c, d, rest);
    __builtin_va_end(rest);
    return answer;
}

}  // namespace nfs::shape12

namespace {

NFS_BIND_CODE(0x00598590, nfs::shape12::CallWithRest<0x598510u>);
NFS_DIAGNOSTIC_CODE(0x00598590, nfs::shape12::CallWithRest<0x598510u>);
NFS_BIND_CODE(0x0083d170, nfs::shape12::InitFromGlobal<NFS_COPY_LOCATION(data_0090D328)>);
NFS_DIAGNOSTIC_CODE(0x0083d170, nfs::shape12::InitFromGlobal<NFS_COPY_LOCATION(data_0090D328)>);

}  // namespace
