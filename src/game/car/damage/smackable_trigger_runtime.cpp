#include "game/car/damage/smackabletrigger.h"
#include "game/world/collision/collision_world_publication.h"

#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::sweep04 { void NFS_THISCALL ReleaseAndUnregister_782ee0(void*); }
namespace nfs::world {
void NFS_THISCALL InitFromCopyAndRelink_782f10(void*, const void*, const float*);
void NFS_THISCALL WCollisionAssets_RemoveTrigger(void*, void*);
}

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* value) { return reinterpret_cast<unsigned>(value); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
void Store(unsigned address, unsigned value) { *reinterpret_cast<volatile Word*>(address) = value; }
void* Pointer(unsigned value) { return reinterpret_cast<void*>(value); }

// Observe the complete physical reply of the existing void boundary.
unsigned FreeReply(memory::FastMem*, void*, unsigned, const char*)
    __attribute__((naked, noipa));
unsigned FreeReply(memory::FastMem*, void*, unsigned, const char*) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "mov 8(%%ebp),%%ecx\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
                 "push 20(%%ebp)\n\tpush 16(%%ebp)\n\tpush 12(%%ebp)\n\t"
                 "call %P[body]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
                 : : [body] "i"(&memory::FastMemFree) : "memory");
}
unsigned UnregisterReply(void*, unsigned) __attribute__((naked, noipa));
unsigned UnregisterReply(void*, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "mov 8(%%ebp),%%eax\n\tmov 12(%%ebp),%%ecx\n\t"
                 "and $-16,%%esp\n\tsub $12,%%esp\n\tpush %%eax\n\t"
                 "call %P[body]\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
                 : : [body] "i"(&world::WCollisionAssets_RemoveTrigger) : "memory");
}
}  // namespace

unsigned SmackableTrigger::Disable() {
    const unsigned trigger = Read(Address(this));
    const unsigned flags = Read(trigger + 0x10u);
    Store(trigger + 0x10u, flags & 0xfffffeffu);
    return trigger;
}
unsigned SmackableTrigger::Enable() {
    const unsigned trigger = Read(Address(this));
    const unsigned flags = Read(trigger + 0x10u);
    Store(trigger + 0x10u, flags | 0x100u);
    return trigger;
}

unsigned SmackableTrigger::MoveIncoming(SmackableTrigger* self,
                                       const volatile unsigned* arguments) {
    const unsigned extent = arguments[1];
    const unsigned matrix = arguments[0];
    const unsigned trigger = Read(Address(self));
    world::InitFromCopyAndRelink_782f10(Pointer(trigger), Pointer(matrix),
                                       reinterpret_cast<const float*>(extent));
    const unsigned flagRecord = Read(Address(self) + 4u);
    const unsigned char flag = *reinterpret_cast<const volatile unsigned char*>(arguments + 2);
    *reinterpret_cast<volatile unsigned char*>(flagRecord + 0x24u) = flag;
    const unsigned quaternion = Read(Address(self) + 4u) + 0x14u;
    using Quaternion = void(const float*, float*);
    CodeAt<Quaternion>(0x005d06a0u)(reinterpret_cast<const float*>(matrix),
                                   reinterpret_cast<float*>(quaternion));
    const unsigned place = Read(Address(self) + 4u) + 4u;
    const unsigned x = Read(matrix + 0x30u);
    Store(place, x);
    const unsigned y = Read(matrix + 0x34u);
    Store(place + 4u, y);
    const unsigned z = Read(matrix + 0x38u);
    Store(place + 8u, z);
    return y;
}
unsigned SmackableTrigger::Move(const float* matrix, const float* extent, unsigned flag) {
    volatile unsigned arguments[3]{Address(matrix), Address(extent), flag};
    return MoveIncoming(this, arguments);
}

unsigned SmackableTrigger::Destroy() {
    const unsigned first = Read(Address(this));
    const unsigned block = Read(first + 0x18u);
    FreeReply(memory::kFastMem, Pointer(block), 0x48u,
              reinterpret_cast<const char*>(NFS_AT(rdata_008A93DC)));
    Store(Read(Address(this)) + 0x18u, 0u);
    const unsigned removed = Read(Address(this));
    const unsigned manager = Address(::nfs::world::VolatileCollisionWorld().root);
    unsigned reply = UnregisterReply(Pointer(removed), manager);
    const unsigned trigger = Read(Address(this));
    if (trigger != 0u) {
        sweep04::ReleaseAndUnregister_782ee0(Pointer(trigger));
        reply = FreeReply(memory::kFastMem, Pointer(trigger), 0x40u, nullptr);
    }
    Store(Address(this), 0u);
    Store(Address(this) + 4u, 0u);
    return reply;
}

void* SmackableTrigger::DeleteIncoming(SmackableTrigger* self,
                                      const volatile unsigned char* flags) {
    self->Destroy();
    unsigned held = Address(self);
    asm volatile("" : "+r"(held) :: "memory");
    if ((*flags & 1u) != 0 && held != 0u)
        FreeReply(memory::kFastMem, Pointer(held), 8u, nullptr);
    return self;
}

unsigned NFS_THISCALL SmackableTrigger::EnableEntry(SmackableTrigger* self) {
    return self->Enable();
}
unsigned NFS_THISCALL SmackableTrigger::DisableEntry(SmackableTrigger* self) {
    return self->Disable();
}
unsigned NFS_THISCALL SmackableTrigger::DestroyEntry(SmackableTrigger* self) {
    return self->Destroy();
}
unsigned NFS_THISCALL SmackableTrigger::MoveEntry(
    SmackableTrigger*, const float*, const float*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $12"
                 : : [body] "i"(&MoveIncoming) : "memory");
}
void* NFS_THISCALL SmackableTrigger::Delete(void*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
                 : : [body] "i"(&DeleteIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x00667fb0, nfs::car::SmackableTrigger::DisableEntry);
NFS_DIAGNOSTIC_CODE(0x00667fb0, nfs::car::SmackableTrigger::DisableEntry);
NFS_BIND_CODE(0x00667fc0, nfs::car::SmackableTrigger::EnableEntry);
NFS_DIAGNOSTIC_CODE(0x00667fc0, nfs::car::SmackableTrigger::EnableEntry);
NFS_BIND_CODE(0x00668070, nfs::car::SmackableTrigger::MoveEntry);
NFS_DIAGNOSTIC_CODE(0x00668070, nfs::car::SmackableTrigger::MoveEntry);
NFS_BIND_CODE(0x0066fb40, nfs::car::SmackableTrigger::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x0066fb40, nfs::car::SmackableTrigger::DestroyEntry);
NFS_BIND_CODE(0x00672810, nfs::car::SmackableTrigger::Delete);
NFS_DIAGNOSTIC_CODE(0x00672810, nfs::car::SmackableTrigger::Delete);
