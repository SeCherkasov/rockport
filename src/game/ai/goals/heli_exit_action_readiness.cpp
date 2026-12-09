#include "game/sim/interface_index_storage.h"
#include "game/ai/goals/aiactionheliexit.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"
namespace nfs::ai::heli_exit {
namespace {
template<class T> T& Global(unsigned address) {return *reinterpret_cast<T*>(address);}
}
void* PlayerBody() {
    void* const player=Global<const volatile unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset))!=0
        ?*Global<void* const volatile*>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset))
        :Opaque<void*>(nullptr);
    // Native still invokes the null session table when the list is empty.
    void* const owner=TableOf<SessionTable>(player).owner(player);
    return TableOf<OwnerTable>(owner).body(owner);
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned FillVelocity(void* body,Vector* output) {
    volatile unsigned frameAnchor=0;
    asm volatile(""::"m"(frameAnchor):"memory");
    unsigned reply;
    asm volatile("movl %%esi,%%ecx\n\tmovl (%%ecx),%%eax\n\tpushl %%edi\n\tcall *0x34(%%eax)"
        :"=a"(reply):"S"(body),"D"(output)
        :"ecx","edx","cc","memory","st","st(1)","st(2)","st(3)","st(4)","st(5)","st(6)","st(7)");
    return reply;
}
}
namespace nfs::ai {
namespace {
using namespace heli_exit;
template<class T> T& Global(unsigned address) {return *reinterpret_cast<T*>(address);}
bool AboveExitHeight(const Vector* here,const Vector* there,unsigned& reply) {
    bool above;
    asm volatile("flds 4(%%esi)\n\tfsubs 4(%%edi)\n\tfcomps %[rise]\n\tfnstsw %%ax\n\ttestb $0x41,%%ah"
        :"+a"(reply),"=@ccz"(above):"S"(here),"D"(there),
         [rise]"m"(NFS_OBJ(data_008EB1F8)):"cc","memory","st");
    return above;
}
__attribute__((noipa,optimize("no-omit-frame-pointer")))
unsigned TestDeparture(const Vector* here,const Vector* there,const Vector* axes,unsigned reply) {
    float roundedX;
    // Native FST32 retains wide X for projection. The distance reloads only
    // rounded X; Y/Z are freshly recomputed after the strict projection gate.
    asm volatile(
        "flds (%%esi)\n\tfsubs (%%edi)\n\tfsts %[rounded]\n\t"
        "flds 4(%%esi)\n\tfsubs 4(%%edi)\n\tflds 8(%%esi)\n\tfsubs 8(%%edi)\n\t"
        "flds 8(%%ebx)\n\tfmul %%st(1),%%st\n\tfxch %%st(3)\n\tfmuls (%%ebx)\n\t"
        "faddp %%st,%%st(3)\n\tflds 4(%%ebx)\n\tfmul %%st(2),%%st\n\tfaddp %%st,%%st(3)\n\t"
        "fxch %%st(2)\n\tfcomps %[zero]\n\tfnstsw %%ax\n\tfstp %%st(1)\n\t"
        "testb $5,%%ah\n\tfstp %%st(0)\n\tjp 1f\n\t"
        "flds 8(%%esi)\n\tfsubs 8(%%edi)\n\tflds 4(%%esi)\n\tfsubs 4(%%edi)\n\t"
        "flds %[rounded]\n\tfld %%st(0)\n\tfmul %%st(1),%%st\n\t"
        "fld %%st(2)\n\tfmul %%st(3),%%st\n\tfaddp %%st,%%st(1)\n\t"
        "fld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp %%st,%%st(1)\n\t"
        "fcomps %[distance]\n\tfstp %%st(0)\n\tfnstsw %%ax\n\tfstp %%st(0)\n\t"
        "testb $0x41,%%ah\n\tfstp %%st(0)\n\tjne 1f\n\tmovb $1,%%al\n\tjmp 2f\n\t"
        "1: xorb %%al,%%al\n\t2:"
        :"+a"(reply),[rounded]"=m"(roundedX)
        :"S"(here),"D"(there),"b"(axes),[zero]"m"(NFS_OBJ(sharedFloatZero)),
         [distance]"m"(NFS_OBJ(rdata_0089160C))
        :"cc","memory","st","st(1)","st(2)","st(3)","st(4)");
    return reply;
}
}
unsigned AIActionHeliExit::IsIdle() {
    void* const player=heli_exit::PlayerBody();
    void* const current=body;
    const auto* const here=heli_exit::TableOf<heli_exit::BodyTable>(current).position(current);
    const auto* const there=heli_exit::TableOf<heli_exit::BodyTable>(player).position(player);
    unsigned reply=reinterpret_cast<unsigned>(there);
    if(stage!=2)return reply&0xffffff00u;
    if(!AboveExitHeight(here,there,reply))return reply&0xffffff00u;
    heli_exit::Vector axes;
    reply=heli_exit::FillVelocity(player,&axes);
    return TestDeparture(here,there,&axes,reply);
}
unsigned NFS_THISCALL IdleHeliExit_427900(void* self) {
    return static_cast<AIActionHeliExit*>(self)->IsIdle();
}
}
NFS_BIND_CODE(0x00427900,nfs::ai::IdleHeliExit_427900);
NFS_DIAGNOSTIC_CODE(0x00427900,nfs::ai::IdleHeliExit_427900);
