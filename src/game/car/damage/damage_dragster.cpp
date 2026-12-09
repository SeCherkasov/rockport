#include "game/car/damage/damagedragster.h"
#include "game/car/damage/damagevehicle.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/damage/damageracer.h"
#include "game/math/legacy/lengthof.h"
#include "game/car/original_data/objects.h"


namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
unsigned char ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}

// Preserve the complete physical callback EAX, including the native incoming
// word when a provider changes only AL or leaves its void reply untouched.
unsigned CallReply(void*, unsigned target, unsigned incoming)
    __attribute__((naked, noipa));
unsigned CallReply(void*, unsigned, unsigned) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "and $-16,%%esp\n\tmov 8(%%ebp),%%ecx\n\t"
                 "mov 12(%%ebp),%%edx\n\tmov 16(%%ebp),%%eax\n\t"
                 "call *%%edx\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
                 : : : "memory");
}
unsigned Invoke(void* object, unsigned slot, unsigned reply, bool tableInEAX) {
    const unsigned table = Read(Address(object));
    const unsigned target = Read(table + slot);
    return CallReply(object, target, tableInEAX ? table : reply);
}

// LengthOf returns ST0 and a physical EAX. Store ST0 straight into actual S4;
// a C++ floating return temporary would hide EAX or insert another FP spill.
unsigned CaptureMagnitude(unsigned incoming, const float*, volatile Word&)
    __attribute__((naked, noipa));
unsigned CaptureMagnitude(unsigned, const float*, volatile Word&) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "and $-16,%%esp\n\tsub $16,%%esp\n\t"
                 "mov 12(%%ebp),%%edx\n\tmov %%edx,(%%esp)\n\t"
                 "mov 8(%%ebp),%%eax\n\tcall %P[length]\n\t"
                 "mov 16(%%ebp),%%edx\n\tfstps (%%edx)\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [length] "i"(&math::LengthOf_410180) : "memory");
}
unsigned ZeroStatus(unsigned reply, const volatile Word& magnitude) {
    asm volatile("flds %[word]\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax"
        : "+a"(reply) : [word] "m"(magnitude) : "st", "memory");
    return reply;
}
unsigned MinimumStatus(unsigned reply, const volatile Word& magnitude) {
    asm volatile("flds %[word]\n\tfcomps " NFS_ASM_AT(rdata_008A9A74, +0x0, 0x008a9a74) "\n\tfnstsw %%ax"
        : "+a"(reply) : [word] "m"(magnitude) : "st", "memory");
    return reply;
}

// The callback's ST0 stays wide through FSUBR/FCOMP, and its complete EAX
// supplies the high half which FNSTSW AX deliberately does not replace.
unsigned DeltaStatus(void*, volatile Word&) __attribute__((naked, noipa));
unsigned DeltaStatus(void*, volatile Word&) {
    asm volatile("push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
                 "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
                 "and $-16,%%esp\n\tmov 8(%%ebp),%%eax\n\t"
                 "mov (%%eax),%%edx\n\tmov %%eax,%%ecx\n\tcall *44(%%edx)\n\t"
                 "mov 12(%%ebp),%%edx\n\tfsubrs (%%edx)\n\t"
                 "fcomps " NFS_ASM_AT(rdata_008AB58C, +0x0, 0x008ab58c) "\n\tfnstsw %%ax\n\t"
                 "mov %%ebp,%%esp\n\tpop %%ebp\n\t"
                 ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
                 : : : "memory");
}
}  // namespace

DamageDragster* DamageDragster::ConstructIncoming(
    DamageDragster* self, const volatile unsigned* arguments) {
    unsigned scratch = arguments[1];
    asm volatile("" : "+r"(scratch) : : "memory");
    void* const params = reinterpret_cast<void*>(arguments[0]);
    DamageRacer::ConstructEntry(reinterpret_cast<DamageRacer*>(self), params,
                               reinterpret_cast<void*>(scratch));
    auto& owner = *static_cast<volatile DamageDragster*>(self);
    owner.primaryTable = NFS_AT(rdata_008AD658, 0x54);
    owner.interfaceTable08 = NFS_AT(rdata_008AD658, 0x4c);
    owner.damageListenerTable = NFS_AT(rdata_008AD658, 0x28);
    owner.collisionListenerTable = NFS_AT(rdata_008AD658, 0x24);
    owner.eventListenerTable = NFS_AT(rdata_008AD658, 0x18);
    owner.sequencerListenerTable = NFS_AT(rdata_008AD658, 0x10);
    owner.tireInterfaceTable = NFS_AT(rdata_008AD658);
    return self;
}

DamageDragster* NFS_THISCALL DamageDragster::ConstructEntry(DamageDragster*, void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&DamageDragster::ConstructIncoming) : "memory");
}

unsigned DamageDragster::CheckTotalingIncoming(DamageDragster* subject,
                                              volatile unsigned& incoming) {
    DamageDragster* const self = Opaque(subject);
    const unsigned collision = incoming;
    unsigned reply = Read(collision + 0x1cu) & 7u;
    if (reply == 3u) return reply;
    void* const part = reinterpret_cast<unsigned char*>(self) + 0x4cu;
    reply = Invoke(part, 0x18u, reply, false);
    if ((reply & 0xffu) != 0) return reply;
    reply = Invoke(self->totalingGuard, 0xbcu, reply, true);
    if ((reply & 0xffu) != 0) return reply;

    reply = Read(Address(self->behaviorOwner) + 8u);
    unsigned vector;
    if (Read(collision + 0x3cu) == reply) {
        if ((ReadByte(collision + 0x1cu) & 8u) != 0) return reply;
        vector = collision + 0x50u;
    } else {
        if (Read(collision + 0x4cu) != reply) return reply;
        if ((ReadByte(collision + 0x1cu) & 0x20u) != 0) return reply;
        vector = collision + 0x60u;
    }
    auto& magnitude = reinterpret_cast<volatile Word&>(incoming);
    reply = CaptureMagnitude(reply, reinterpret_cast<const float*>(vector), magnitude);
    reply = ZeroStatus(reply, magnitude);
    if ((reply & 0x4100u) != 0) return reply;
    reply = MinimumStatus(reply, magnitude);
    if ((reply & 0x4100u) != 0) return reply;
    void* const body = self->behaviorOwner;
    reply = Invoke(body, 0x54u, reply, false);
    reply = DeltaStatus(reinterpret_cast<void*>(reply), magnitude);
    if ((reply & 0x4100u) != 0) return reply;
    return Invoke(part, 0x1cu, reply, true);
}

unsigned DamageDragster::CheckTotaling(void* collision) {
    volatile unsigned incoming = Address(collision);
    return CheckTotalingIncoming(this, incoming);
}

unsigned NFS_THISCALL DamageDragster::CheckTotalingEntry(DamageDragster*, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [body] "i"(&DamageDragster::CheckTotalingIncoming) : "memory");
}

unsigned DamageDragster::OnCollision(void* collision) {
    void* const heldCollision = Opaque(collision);
    reinterpret_cast<DamageVehicle*>(this)->OnCollision(heldCollision);
    return CheckTotalingEntry(this, Address(heldCollision));
}

unsigned NFS_THISCALL DamageDragster::OnCollisionEntry(void* listener, void* collision) {
    auto* const owner = reinterpret_cast<DamageDragster*>(Address(listener) - 0x54u);
    return owner->OnCollision(collision);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b9c20, nfs::car::DamageDragster::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006b9c20, nfs::car::DamageDragster::ConstructEntry);
NFS_BIND_CODE(0x0069c950, nfs::car::DamageDragster::CheckTotalingEntry);
NFS_DIAGNOSTIC_CODE(0x0069c950, nfs::car::DamageDragster::CheckTotalingEntry);
NFS_BIND_CODE(0x006a87c0, nfs::car::DamageDragster::OnCollisionEntry);
NFS_DIAGNOSTIC_CODE(0x006a87c0, nfs::car::DamageDragster::OnCollisionEntry);
