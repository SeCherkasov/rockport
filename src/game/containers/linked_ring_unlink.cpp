#include "game/containers/linked_list.h"
#include "core/hook.h"

namespace nfs::containers {
namespace {

// The incoming pointer addresses the cursor cell, not the hook. Native
// EAX retains the hook and ECX/EDX retain the neighbours. Neither the cursor
// nor the hook is written unless it aliases one of the neighbouring links.
template <unsigned Identity>
__attribute__((naked, noipa))
RingLinks* NFS_THISCALL DetachCurrentRingHook(RingLinks* const*) {
    asm volatile(
        "movl (%%ecx),%%eax\n\tmovl (%%eax),%%ecx\n\t"
        "movl %c[previous](%%eax),%%edx\n\t"
        "movl %%ecx,(%%edx)\n\tmovl %%edx,%c[previous](%%ecx)\n\tret"
        : : [previous] "i"(offsetof(RingLinks, previous)) : "memory");
}

}  // namespace

RingLinks* RingLinks::Unlink() {
    auto* const links = static_cast<volatile RingLinks*>(this);
    void* const ahead = links->next;
    void* const back = links->previous;
    static_cast<volatile RingLinks*>(back)->next = ahead;
    static_cast<volatile RingLinks*>(ahead)->previous = back;
    return this;
}

template <unsigned Identity>
RingLinks* NFS_STDCALL RingLinks::UnlinkStorage(void* storage) {
    return static_cast<RingLinks*>(storage)->Unlink();
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x004621b0, nfs::containers::RingLinks::UnlinkStorage<0x004621b0>);
NFS_DIAGNOSTIC_CODE(0x004621b0, nfs::containers::RingLinks::UnlinkStorage<0x004621b0>);
NFS_BIND_CODE(0x004622b0, nfs::containers::RingLinks::UnlinkStorage<0x004622b0>);
NFS_DIAGNOSTIC_CODE(0x004622b0, nfs::containers::RingLinks::UnlinkStorage<0x004622b0>);
NFS_BIND_CODE(0x00462310, nfs::containers::RingLinks::UnlinkStorage<0x00462310>);
NFS_DIAGNOSTIC_CODE(0x00462310, nfs::containers::RingLinks::UnlinkStorage<0x00462310>);
NFS_BIND_CODE(0x00462370, nfs::containers::RingLinks::UnlinkStorage<0x00462370>);
NFS_DIAGNOSTIC_CODE(0x00462370, nfs::containers::RingLinks::UnlinkStorage<0x00462370>);
NFS_BIND_CODE(0x0046f170, nfs::containers::RingLinks::UnlinkStorage<0x0046f170>);
NFS_DIAGNOSTIC_CODE(0x0046f170, nfs::containers::RingLinks::UnlinkStorage<0x0046f170>);
NFS_BIND_CODE(0x0046f210, nfs::containers::RingLinks::UnlinkStorage<0x0046f210>);
NFS_DIAGNOSTIC_CODE(0x0046f210, nfs::containers::RingLinks::UnlinkStorage<0x0046f210>);
NFS_BIND_CODE(0x004ff960, nfs::containers::RingLinks::UnlinkStorage<0x004ff960>);
NFS_DIAGNOSTIC_CODE(0x004ff960, nfs::containers::RingLinks::UnlinkStorage<0x004ff960>);
NFS_BIND_CODE(0x004ffb00, nfs::containers::RingLinks::UnlinkStorage<0x004ffb00>);
NFS_DIAGNOSTIC_CODE(0x004ffb00, nfs::containers::RingLinks::UnlinkStorage<0x004ffb00>);
NFS_BIND_CODE(0x004ffd70, nfs::containers::RingLinks::UnlinkStorage<0x004ffd70>);
NFS_DIAGNOSTIC_CODE(0x004ffd70, nfs::containers::RingLinks::UnlinkStorage<0x004ffd70>);
NFS_BIND_CODE(0x00577ad0, nfs::containers::RingLinks::UnlinkStorage<0x00577ad0>);
NFS_DIAGNOSTIC_CODE(0x00577ad0, nfs::containers::RingLinks::UnlinkStorage<0x00577ad0>);
NFS_BIND_CODE(0x00577de0, nfs::containers::RingLinks::UnlinkStorage<0x00577de0>);
NFS_DIAGNOSTIC_CODE(0x00577de0, nfs::containers::RingLinks::UnlinkStorage<0x00577de0>);
NFS_BIND_CODE(0x00654c60, nfs::containers::RingLinks::UnlinkStorage<0x00654c60>);
NFS_DIAGNOSTIC_CODE(0x00654c60, nfs::containers::RingLinks::UnlinkStorage<0x00654c60>);
NFS_BIND_CODE(0x00654d90, nfs::containers::RingLinks::UnlinkStorage<0x00654d90>);
NFS_DIAGNOSTIC_CODE(0x00654d90, nfs::containers::RingLinks::UnlinkStorage<0x00654d90>);
NFS_BIND_CODE(0x00654e20, nfs::containers::RingLinks::UnlinkStorage<0x00654e20>);
NFS_DIAGNOSTIC_CODE(0x00654e20, nfs::containers::RingLinks::UnlinkStorage<0x00654e20>);
NFS_BIND_CODE(0x00654ed0, nfs::containers::RingLinks::UnlinkStorage<0x00654ed0>);
NFS_DIAGNOSTIC_CODE(0x00654ed0, nfs::containers::RingLinks::UnlinkStorage<0x00654ed0>);
NFS_BIND_CODE(0x00654f30, nfs::containers::RingLinks::UnlinkStorage<0x00654f30>);
NFS_DIAGNOSTIC_CODE(0x00654f30, nfs::containers::RingLinks::UnlinkStorage<0x00654f30>);
NFS_BIND_CODE(0x00654f80, nfs::containers::RingLinks::UnlinkStorage<0x00654f80>);
NFS_DIAGNOSTIC_CODE(0x00654f80, nfs::containers::RingLinks::UnlinkStorage<0x00654f80>);
NFS_BIND_CODE(0x0066d030, nfs::containers::RingLinks::UnlinkStorage<0x0066d030>);
NFS_DIAGNOSTIC_CODE(0x0066d030, nfs::containers::RingLinks::UnlinkStorage<0x0066d030>);
NFS_BIND_CODE(0x006cc0d0, nfs::containers::RingLinks::UnlinkStorage<0x006cc0d0>);
NFS_DIAGNOSTIC_CODE(0x006cc0d0, nfs::containers::RingLinks::UnlinkStorage<0x006cc0d0>);
NFS_BIND_CODE(0x00725880, nfs::containers::RingLinks::UnlinkStorage<0x00725880>);
NFS_DIAGNOSTIC_CODE(0x00725880, nfs::containers::RingLinks::UnlinkStorage<0x00725880>);
NFS_BIND_CODE(0x00725900, nfs::containers::RingLinks::UnlinkStorage<0x00725900>);
NFS_DIAGNOSTIC_CODE(0x00725900, nfs::containers::RingLinks::UnlinkStorage<0x00725900>);
NFS_BIND_CODE(0x007259e0, nfs::containers::RingLinks::UnlinkStorage<0x007259e0>);
NFS_DIAGNOSTIC_CODE(0x007259e0, nfs::containers::RingLinks::UnlinkStorage<0x007259e0>);
NFS_BIND_CODE(0x00725ac0, nfs::containers::RingLinks::UnlinkStorage<0x00725ac0>);
NFS_DIAGNOSTIC_CODE(0x00725ac0, nfs::containers::RingLinks::UnlinkStorage<0x00725ac0>);
NFS_BIND_CODE(0x00725b30, nfs::containers::RingLinks::UnlinkStorage<0x00725b30>);
NFS_DIAGNOSTIC_CODE(0x00725b30, nfs::containers::RingLinks::UnlinkStorage<0x00725b30>);
NFS_BIND_CODE(0x00725b90, nfs::containers::RingLinks::UnlinkStorage<0x00725b90>);
NFS_DIAGNOSTIC_CODE(0x00725b90, nfs::containers::RingLinks::UnlinkStorage<0x00725b90>);
NFS_BIND_CODE(0x00725c90, nfs::containers::RingLinks::UnlinkStorage<0x00725c90>);
NFS_DIAGNOSTIC_CODE(0x00725c90, nfs::containers::RingLinks::UnlinkStorage<0x00725c90>);
NFS_BIND_CODE(0x00725d60, nfs::containers::RingLinks::UnlinkStorage<0x00725d60>);
NFS_DIAGNOSTIC_CODE(0x00725d60, nfs::containers::RingLinks::UnlinkStorage<0x00725d60>);
NFS_BIND_CODE(0x0073ef30, nfs::containers::RingLinks::UnlinkStorage<0x0073ef30>);
NFS_DIAGNOSTIC_CODE(0x0073ef30, nfs::containers::RingLinks::UnlinkStorage<0x0073ef30>);
NFS_BIND_CODE(0x0073ef90, nfs::containers::RingLinks::UnlinkStorage<0x0073ef90>);
NFS_DIAGNOSTIC_CODE(0x0073ef90, nfs::containers::RingLinks::UnlinkStorage<0x0073ef90>);
NFS_BIND_CODE(0x0073eff0, nfs::containers::RingLinks::UnlinkStorage<0x0073eff0>);
NFS_DIAGNOSTIC_CODE(0x0073eff0, nfs::containers::RingLinks::UnlinkStorage<0x0073eff0>);
NFS_BIND_CODE(0x0073f050, nfs::containers::RingLinks::UnlinkStorage<0x0073f050>);
NFS_DIAGNOSTIC_CODE(0x0073f050, nfs::containers::RingLinks::UnlinkStorage<0x0073f050>);
NFS_BIND_CODE(0x0073f0e0, nfs::containers::RingLinks::UnlinkStorage<0x0073f0e0>);
NFS_DIAGNOSTIC_CODE(0x0073f0e0, nfs::containers::RingLinks::UnlinkStorage<0x0073f0e0>);
NFS_BIND_CODE(0x0073f3b0, nfs::containers::RingLinks::UnlinkStorage<0x0073f3b0>);
NFS_DIAGNOSTIC_CODE(0x0073f3b0, nfs::containers::RingLinks::UnlinkStorage<0x0073f3b0>);
NFS_BIND_CODE(0x0073f560, nfs::containers::RingLinks::UnlinkStorage<0x0073f560>);
NFS_DIAGNOSTIC_CODE(0x0073f560, nfs::containers::RingLinks::UnlinkStorage<0x0073f560>);
NFS_BIND_CODE(0x0078f160, nfs::containers::RingLinks::UnlinkStorage<0x0078f160>);
NFS_DIAGNOSTIC_CODE(0x0078f160, nfs::containers::RingLinks::UnlinkStorage<0x0078f160>);
NFS_BIND_CODE(0x0078f250, nfs::containers::RingLinks::UnlinkStorage<0x0078f250>);
NFS_DIAGNOSTIC_CODE(0x0078f250, nfs::containers::RingLinks::UnlinkStorage<0x0078f250>);
NFS_BIND_CODE(0x0078f380, nfs::containers::RingLinks::UnlinkStorage<0x0078f380>);
NFS_DIAGNOSTIC_CODE(0x0078f380, nfs::containers::RingLinks::UnlinkStorage<0x0078f380>);
NFS_BIND_CODE(0x0078f440, nfs::containers::RingLinks::UnlinkStorage<0x0078f440>);
NFS_DIAGNOSTIC_CODE(0x0078f440, nfs::containers::RingLinks::UnlinkStorage<0x0078f440>);

NFS_BIND_CODE(0x00402a00, nfs::containers::RingLinks::UnlinkStorage<0x004621b0>);
NFS_DIAGNOSTIC_CODE(0x00402a00, nfs::containers::RingLinks::UnlinkStorage<0x004621b0>);
NFS_BIND_CODE(0x00448a30, nfs::containers::RingLinks::UnlinkStorage<0x004621b0>);
NFS_DIAGNOSTIC_CODE(0x00448a30, nfs::containers::RingLinks::UnlinkStorage<0x004621b0>);
NFS_BIND_CODE(0x00448af0, nfs::containers::RingLinks::UnlinkStorage<0x004621b0>);
NFS_DIAGNOSTIC_CODE(0x00448af0, nfs::containers::RingLinks::UnlinkStorage<0x004621b0>);

NFS_BIND_CODE(0x00462390, nfs::containers::DetachCurrentRingHook<0x00462390>);
NFS_DIAGNOSTIC_CODE(0x00462390, nfs::containers::DetachCurrentRingHook<0x00462390>);
NFS_BIND_CODE(0x004623b0, nfs::containers::DetachCurrentRingHook<0x004623b0>);
NFS_DIAGNOSTIC_CODE(0x004623b0, nfs::containers::DetachCurrentRingHook<0x004623b0>);
NFS_BIND_CODE(0x0046f190, nfs::containers::DetachCurrentRingHook<0x0046f190>);
NFS_DIAGNOSTIC_CODE(0x0046f190, nfs::containers::DetachCurrentRingHook<0x0046f190>);
NFS_BIND_CODE(0x0046f230, nfs::containers::DetachCurrentRingHook<0x0046f230>);
NFS_DIAGNOSTIC_CODE(0x0046f230, nfs::containers::DetachCurrentRingHook<0x0046f230>);
NFS_BIND_CODE(0x004ff5e0, nfs::containers::DetachCurrentRingHook<0x004ff5e0>);
NFS_DIAGNOSTIC_CODE(0x004ff5e0, nfs::containers::DetachCurrentRingHook<0x004ff5e0>);
NFS_BIND_CODE(0x004ffd20, nfs::containers::DetachCurrentRingHook<0x004ffd20>);
NFS_DIAGNOSTIC_CODE(0x004ffd20, nfs::containers::DetachCurrentRingHook<0x004ffd20>);
NFS_BIND_CODE(0x004ffe50, nfs::containers::DetachCurrentRingHook<0x004ffe50>);
NFS_DIAGNOSTIC_CODE(0x004ffe50, nfs::containers::DetachCurrentRingHook<0x004ffe50>);
NFS_BIND_CODE(0x004ffe60, nfs::containers::DetachCurrentRingHook<0x004ffe60>);
NFS_DIAGNOSTIC_CODE(0x004ffe60, nfs::containers::DetachCurrentRingHook<0x004ffe60>);
NFS_BIND_CODE(0x004ffe80, nfs::containers::DetachCurrentRingHook<0x004ffe80>);
NFS_DIAGNOSTIC_CODE(0x004ffe80, nfs::containers::DetachCurrentRingHook<0x004ffe80>);
NFS_BIND_CODE(0x004ffea0, nfs::containers::DetachCurrentRingHook<0x004ffea0>);
NFS_DIAGNOSTIC_CODE(0x004ffea0, nfs::containers::DetachCurrentRingHook<0x004ffea0>);
NFS_BIND_CODE(0x004ffeb0, nfs::containers::DetachCurrentRingHook<0x004ffeb0>);
NFS_DIAGNOSTIC_CODE(0x004ffeb0, nfs::containers::DetachCurrentRingHook<0x004ffeb0>);
NFS_BIND_CODE(0x004ffed0, nfs::containers::DetachCurrentRingHook<0x004ffed0>);
NFS_DIAGNOSTIC_CODE(0x004ffed0, nfs::containers::DetachCurrentRingHook<0x004ffed0>);
NFS_BIND_CODE(0x004ffee0, nfs::containers::DetachCurrentRingHook<0x004ffee0>);
NFS_DIAGNOSTIC_CODE(0x004ffee0, nfs::containers::DetachCurrentRingHook<0x004ffee0>);
NFS_BIND_CODE(0x004fff00, nfs::containers::DetachCurrentRingHook<0x004fff00>);
NFS_DIAGNOSTIC_CODE(0x004fff00, nfs::containers::DetachCurrentRingHook<0x004fff00>);
NFS_BIND_CODE(0x004fff10, nfs::containers::DetachCurrentRingHook<0x004fff10>);
NFS_DIAGNOSTIC_CODE(0x004fff10, nfs::containers::DetachCurrentRingHook<0x004fff10>);
NFS_BIND_CODE(0x004fff20, nfs::containers::DetachCurrentRingHook<0x004fff20>);
NFS_DIAGNOSTIC_CODE(0x004fff20, nfs::containers::DetachCurrentRingHook<0x004fff20>);
NFS_BIND_CODE(0x004fff30, nfs::containers::DetachCurrentRingHook<0x004fff30>);
NFS_DIAGNOSTIC_CODE(0x004fff30, nfs::containers::DetachCurrentRingHook<0x004fff30>);
NFS_BIND_CODE(0x004fff40, nfs::containers::DetachCurrentRingHook<0x004fff40>);
NFS_DIAGNOSTIC_CODE(0x004fff40, nfs::containers::DetachCurrentRingHook<0x004fff40>);
NFS_BIND_CODE(0x004ffff0, nfs::containers::DetachCurrentRingHook<0x004ffff0>);
NFS_DIAGNOSTIC_CODE(0x004ffff0, nfs::containers::DetachCurrentRingHook<0x004ffff0>);
NFS_BIND_CODE(0x00500000, nfs::containers::DetachCurrentRingHook<0x00500000>);
NFS_DIAGNOSTIC_CODE(0x00500000, nfs::containers::DetachCurrentRingHook<0x00500000>);
NFS_BIND_CODE(0x00519e00, nfs::containers::DetachCurrentRingHook<0x00519e00>);
NFS_DIAGNOSTIC_CODE(0x00519e00, nfs::containers::DetachCurrentRingHook<0x00519e00>);
NFS_BIND_CODE(0x00519ee0, nfs::containers::DetachCurrentRingHook<0x00519ee0>);
NFS_DIAGNOSTIC_CODE(0x00519ee0, nfs::containers::DetachCurrentRingHook<0x00519ee0>);
NFS_BIND_CODE(0x00519f70, nfs::containers::DetachCurrentRingHook<0x00519f70>);
NFS_DIAGNOSTIC_CODE(0x00519f70, nfs::containers::DetachCurrentRingHook<0x00519f70>);
NFS_BIND_CODE(0x00519f80, nfs::containers::DetachCurrentRingHook<0x00519f80>);
NFS_DIAGNOSTIC_CODE(0x00519f80, nfs::containers::DetachCurrentRingHook<0x00519f80>);
NFS_BIND_CODE(0x00519f90, nfs::containers::DetachCurrentRingHook<0x00519f90>);
NFS_DIAGNOSTIC_CODE(0x00519f90, nfs::containers::DetachCurrentRingHook<0x00519f90>);
NFS_BIND_CODE(0x00519fb0, nfs::containers::DetachCurrentRingHook<0x00519fb0>);
NFS_DIAGNOSTIC_CODE(0x00519fb0, nfs::containers::DetachCurrentRingHook<0x00519fb0>);
NFS_BIND_CODE(0x00577fd0, nfs::containers::DetachCurrentRingHook<0x00577fd0>);
NFS_DIAGNOSTIC_CODE(0x00577fd0, nfs::containers::DetachCurrentRingHook<0x00577fd0>);
NFS_BIND_CODE(0x00577fe0, nfs::containers::DetachCurrentRingHook<0x00577fe0>);
NFS_DIAGNOSTIC_CODE(0x00577fe0, nfs::containers::DetachCurrentRingHook<0x00577fe0>);
NFS_BIND_CODE(0x00578010, nfs::containers::DetachCurrentRingHook<0x00578010>);
NFS_DIAGNOSTIC_CODE(0x00578010, nfs::containers::DetachCurrentRingHook<0x00578010>);
NFS_BIND_CODE(0x00654f50, nfs::containers::DetachCurrentRingHook<0x00654f50>);
NFS_DIAGNOSTIC_CODE(0x00654f50, nfs::containers::DetachCurrentRingHook<0x00654f50>);
NFS_BIND_CODE(0x00655200, nfs::containers::DetachCurrentRingHook<0x00655200>);
NFS_DIAGNOSTIC_CODE(0x00655200, nfs::containers::DetachCurrentRingHook<0x00655200>);
NFS_BIND_CODE(0x00655570, nfs::containers::DetachCurrentRingHook<0x00655570>);
NFS_DIAGNOSTIC_CODE(0x00655570, nfs::containers::DetachCurrentRingHook<0x00655570>);
NFS_BIND_CODE(0x00655580, nfs::containers::DetachCurrentRingHook<0x00655580>);
NFS_DIAGNOSTIC_CODE(0x00655580, nfs::containers::DetachCurrentRingHook<0x00655580>);
NFS_BIND_CODE(0x00655590, nfs::containers::DetachCurrentRingHook<0x00655590>);
NFS_DIAGNOSTIC_CODE(0x00655590, nfs::containers::DetachCurrentRingHook<0x00655590>);
NFS_BIND_CODE(0x006555a0, nfs::containers::DetachCurrentRingHook<0x006555a0>);
NFS_DIAGNOSTIC_CODE(0x006555a0, nfs::containers::DetachCurrentRingHook<0x006555a0>);
NFS_BIND_CODE(0x0066d990, nfs::containers::DetachCurrentRingHook<0x0066d990>);
NFS_DIAGNOSTIC_CODE(0x0066d990, nfs::containers::DetachCurrentRingHook<0x0066d990>);
NFS_BIND_CODE(0x00694ec0, nfs::containers::DetachCurrentRingHook<0x00694ec0>);
NFS_DIAGNOSTIC_CODE(0x00694ec0, nfs::containers::DetachCurrentRingHook<0x00694ec0>);
NFS_BIND_CODE(0x00694ed0, nfs::containers::DetachCurrentRingHook<0x00694ed0>);
NFS_DIAGNOSTIC_CODE(0x00694ed0, nfs::containers::DetachCurrentRingHook<0x00694ed0>);
NFS_BIND_CODE(0x006cc050, nfs::containers::DetachCurrentRingHook<0x006cc050>);
NFS_DIAGNOSTIC_CODE(0x006cc050, nfs::containers::DetachCurrentRingHook<0x006cc050>);
NFS_BIND_CODE(0x006cc0f0, nfs::containers::DetachCurrentRingHook<0x006cc0f0>);
NFS_DIAGNOSTIC_CODE(0x006cc0f0, nfs::containers::DetachCurrentRingHook<0x006cc0f0>);
NFS_BIND_CODE(0x00725a20, nfs::containers::DetachCurrentRingHook<0x00725a20>);
NFS_DIAGNOSTIC_CODE(0x00725a20, nfs::containers::DetachCurrentRingHook<0x00725a20>);
NFS_BIND_CODE(0x00725b50, nfs::containers::DetachCurrentRingHook<0x00725b50>);
NFS_DIAGNOSTIC_CODE(0x00725b50, nfs::containers::DetachCurrentRingHook<0x00725b50>);
NFS_BIND_CODE(0x00725cb0, nfs::containers::DetachCurrentRingHook<0x00725cb0>);
NFS_DIAGNOSTIC_CODE(0x00725cb0, nfs::containers::DetachCurrentRingHook<0x00725cb0>);
NFS_BIND_CODE(0x00725f40, nfs::containers::DetachCurrentRingHook<0x00725f40>);
NFS_DIAGNOSTIC_CODE(0x00725f40, nfs::containers::DetachCurrentRingHook<0x00725f40>);
NFS_BIND_CODE(0x00725fe0, nfs::containers::DetachCurrentRingHook<0x00725fe0>);
NFS_DIAGNOSTIC_CODE(0x00725fe0, nfs::containers::DetachCurrentRingHook<0x00725fe0>);
NFS_BIND_CODE(0x00725ff0, nfs::containers::DetachCurrentRingHook<0x00725ff0>);
NFS_DIAGNOSTIC_CODE(0x00725ff0, nfs::containers::DetachCurrentRingHook<0x00725ff0>);
NFS_BIND_CODE(0x00726000, nfs::containers::DetachCurrentRingHook<0x00726000>);
NFS_DIAGNOSTIC_CODE(0x00726000, nfs::containers::DetachCurrentRingHook<0x00726000>);
NFS_BIND_CODE(0x00726010, nfs::containers::DetachCurrentRingHook<0x00726010>);
NFS_DIAGNOSTIC_CODE(0x00726010, nfs::containers::DetachCurrentRingHook<0x00726010>);
NFS_BIND_CODE(0x00726020, nfs::containers::DetachCurrentRingHook<0x00726020>);
NFS_DIAGNOSTIC_CODE(0x00726020, nfs::containers::DetachCurrentRingHook<0x00726020>);
NFS_BIND_CODE(0x00726030, nfs::containers::DetachCurrentRingHook<0x00726030>);
NFS_DIAGNOSTIC_CODE(0x00726030, nfs::containers::DetachCurrentRingHook<0x00726030>);
NFS_BIND_CODE(0x00726040, nfs::containers::DetachCurrentRingHook<0x00726040>);
NFS_DIAGNOSTIC_CODE(0x00726040, nfs::containers::DetachCurrentRingHook<0x00726040>);
NFS_BIND_CODE(0x00726050, nfs::containers::DetachCurrentRingHook<0x00726050>);
NFS_DIAGNOSTIC_CODE(0x00726050, nfs::containers::DetachCurrentRingHook<0x00726050>);
NFS_BIND_CODE(0x00726070, nfs::containers::DetachCurrentRingHook<0x00726070>);
NFS_DIAGNOSTIC_CODE(0x00726070, nfs::containers::DetachCurrentRingHook<0x00726070>);
NFS_BIND_CODE(0x00726080, nfs::containers::DetachCurrentRingHook<0x00726080>);
NFS_DIAGNOSTIC_CODE(0x00726080, nfs::containers::DetachCurrentRingHook<0x00726080>);
NFS_BIND_CODE(0x00726240, nfs::containers::DetachCurrentRingHook<0x00726240>);
NFS_DIAGNOSTIC_CODE(0x00726240, nfs::containers::DetachCurrentRingHook<0x00726240>);
NFS_BIND_CODE(0x00726290, nfs::containers::DetachCurrentRingHook<0x00726290>);
NFS_DIAGNOSTIC_CODE(0x00726290, nfs::containers::DetachCurrentRingHook<0x00726290>);
NFS_BIND_CODE(0x007262b0, nfs::containers::DetachCurrentRingHook<0x007262b0>);
NFS_DIAGNOSTIC_CODE(0x007262b0, nfs::containers::DetachCurrentRingHook<0x007262b0>);
NFS_BIND_CODE(0x007262d0, nfs::containers::DetachCurrentRingHook<0x007262d0>);
NFS_DIAGNOSTIC_CODE(0x007262d0, nfs::containers::DetachCurrentRingHook<0x007262d0>);
NFS_BIND_CODE(0x007262e0, nfs::containers::DetachCurrentRingHook<0x007262e0>);
NFS_DIAGNOSTIC_CODE(0x007262e0, nfs::containers::DetachCurrentRingHook<0x007262e0>);
NFS_BIND_CODE(0x0073f220, nfs::containers::DetachCurrentRingHook<0x0073f220>);
NFS_DIAGNOSTIC_CODE(0x0073f220, nfs::containers::DetachCurrentRingHook<0x0073f220>);
NFS_BIND_CODE(0x0073f500, nfs::containers::DetachCurrentRingHook<0x0073f500>);
NFS_DIAGNOSTIC_CODE(0x0073f500, nfs::containers::DetachCurrentRingHook<0x0073f500>);
NFS_BIND_CODE(0x0073f5b0, nfs::containers::DetachCurrentRingHook<0x0073f5b0>);
NFS_DIAGNOSTIC_CODE(0x0073f5b0, nfs::containers::DetachCurrentRingHook<0x0073f5b0>);
NFS_BIND_CODE(0x0073f5c0, nfs::containers::DetachCurrentRingHook<0x0073f5c0>);
NFS_DIAGNOSTIC_CODE(0x0073f5c0, nfs::containers::DetachCurrentRingHook<0x0073f5c0>);
NFS_BIND_CODE(0x0073f940, nfs::containers::DetachCurrentRingHook<0x0073f940>);
NFS_DIAGNOSTIC_CODE(0x0073f940, nfs::containers::DetachCurrentRingHook<0x0073f940>);
NFS_BIND_CODE(0x0073f980, nfs::containers::DetachCurrentRingHook<0x0073f980>);
NFS_DIAGNOSTIC_CODE(0x0073f980, nfs::containers::DetachCurrentRingHook<0x0073f980>);
NFS_BIND_CODE(0x0073f990, nfs::containers::DetachCurrentRingHook<0x0073f990>);
NFS_DIAGNOSTIC_CODE(0x0073f990, nfs::containers::DetachCurrentRingHook<0x0073f990>);
NFS_BIND_CODE(0x0073f9a0, nfs::containers::DetachCurrentRingHook<0x0073f9a0>);
NFS_DIAGNOSTIC_CODE(0x0073f9a0, nfs::containers::DetachCurrentRingHook<0x0073f9a0>);
NFS_BIND_CODE(0x0073f9b0, nfs::containers::DetachCurrentRingHook<0x0073f9b0>);
NFS_DIAGNOSTIC_CODE(0x0073f9b0, nfs::containers::DetachCurrentRingHook<0x0073f9b0>);
NFS_BIND_CODE(0x0073f9c0, nfs::containers::DetachCurrentRingHook<0x0073f9c0>);
NFS_DIAGNOSTIC_CODE(0x0073f9c0, nfs::containers::DetachCurrentRingHook<0x0073f9c0>);
NFS_BIND_CODE(0x0073f9d0, nfs::containers::DetachCurrentRingHook<0x0073f9d0>);
NFS_DIAGNOSTIC_CODE(0x0073f9d0, nfs::containers::DetachCurrentRingHook<0x0073f9d0>);
NFS_BIND_CODE(0x0073f9e0, nfs::containers::DetachCurrentRingHook<0x0073f9e0>);
NFS_DIAGNOSTIC_CODE(0x0073f9e0, nfs::containers::DetachCurrentRingHook<0x0073f9e0>);
NFS_BIND_CODE(0x0073f9f0, nfs::containers::DetachCurrentRingHook<0x0073f9f0>);
NFS_DIAGNOSTIC_CODE(0x0073f9f0, nfs::containers::DetachCurrentRingHook<0x0073f9f0>);
NFS_BIND_CODE(0x0073fa00, nfs::containers::DetachCurrentRingHook<0x0073fa00>);
NFS_DIAGNOSTIC_CODE(0x0073fa00, nfs::containers::DetachCurrentRingHook<0x0073fa00>);
NFS_BIND_CODE(0x0073fa90, nfs::containers::DetachCurrentRingHook<0x0073fa90>);
NFS_DIAGNOSTIC_CODE(0x0073fa90, nfs::containers::DetachCurrentRingHook<0x0073fa90>);
NFS_BIND_CODE(0x0073fac0, nfs::containers::DetachCurrentRingHook<0x0073fac0>);
NFS_DIAGNOSTIC_CODE(0x0073fac0, nfs::containers::DetachCurrentRingHook<0x0073fac0>);
NFS_BIND_CODE(0x0076a400, nfs::containers::DetachCurrentRingHook<0x0076a400>);
NFS_DIAGNOSTIC_CODE(0x0076a400, nfs::containers::DetachCurrentRingHook<0x0076a400>);
NFS_BIND_CODE(0x0078f180, nfs::containers::DetachCurrentRingHook<0x0078f180>);
NFS_DIAGNOSTIC_CODE(0x0078f180, nfs::containers::DetachCurrentRingHook<0x0078f180>);
NFS_BIND_CODE(0x0078f270, nfs::containers::DetachCurrentRingHook<0x0078f270>);
NFS_DIAGNOSTIC_CODE(0x0078f270, nfs::containers::DetachCurrentRingHook<0x0078f270>);
NFS_BIND_CODE(0x0078f2e0, nfs::containers::DetachCurrentRingHook<0x0078f2e0>);
NFS_DIAGNOSTIC_CODE(0x0078f2e0, nfs::containers::DetachCurrentRingHook<0x0078f2e0>);
NFS_BIND_CODE(0x0078f3a0, nfs::containers::DetachCurrentRingHook<0x0078f3a0>);
NFS_DIAGNOSTIC_CODE(0x0078f3a0, nfs::containers::DetachCurrentRingHook<0x0078f3a0>);
NFS_BIND_CODE(0x0078f460, nfs::containers::DetachCurrentRingHook<0x0078f460>);
NFS_DIAGNOSTIC_CODE(0x0078f460, nfs::containers::DetachCurrentRingHook<0x0078f460>);
NFS_BIND_CODE(0x0078f560, nfs::containers::DetachCurrentRingHook<0x0078f560>);
NFS_DIAGNOSTIC_CODE(0x0078f560, nfs::containers::DetachCurrentRingHook<0x0078f560>);
NFS_BIND_CODE(0x007a7f40, nfs::containers::DetachCurrentRingHook<0x007a7f40>);
NFS_DIAGNOSTIC_CODE(0x007a7f40, nfs::containers::DetachCurrentRingHook<0x007a7f40>);
NFS_BIND_CODE(0x007a7f50, nfs::containers::DetachCurrentRingHook<0x007a7f50>);
NFS_DIAGNOSTIC_CODE(0x007a7f50, nfs::containers::DetachCurrentRingHook<0x007a7f50>);
