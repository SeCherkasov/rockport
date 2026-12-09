#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/car/physics/explosion_physics_object.h"
#include "game/car/physics/physicsobject.h"
#include "game/memory/pools/fast_memory.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::car {
namespace {
template<class T> T Read(const volatile void* storage, unsigned offset = 0) {
    typedef T Alias __attribute__((may_alias, aligned(1)));
    return *reinterpret_cast<const volatile Alias*>(
        static_cast<const volatile unsigned char*>(storage) + offset);
}
template<class T> void Store(volatile void* storage, unsigned offset, T value) {
    typedef T Alias __attribute__((may_alias, aligned(1)));
    *reinterpret_cast<volatile Alias*>(static_cast<volatile unsigned char*>(storage) + offset) = value;
}
void* Part(void* owner, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + offset);
}
using MemberDestroy = void NFS_THISCALL(void*);

// Native687652 reads the registry, pushes the held node, then stores its table.
__attribute__((naked, noipa)) void RemoveMember(void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 8(%%ebp),%%edx\n\tmov 4(%%edx),%%ecx\n\tpush %%edx\n\t"
        "movl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",(%%edx)\n\tcall %P[remove]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [remove] "i"(&stl::SortedRemoveValue8) : "memory");
}
}

struct ExplosionPhysicsObject::DestructionFrame {
    ExplosionPhysicsObject* volatile savedSelf; // E-16
    unsigned unk_04;
    unsigned unk_08;
    volatile int credit;                       // E-4
};
struct ExplosionPhysicsObject::Destruction {
    ExplosionPhysicsObject* self;
    DestructionFrame* frame;
    void* heldMember;
};

void ExplosionPhysicsObject::RunDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    auto* const self = work.self;
    work.frame->savedSelf = self;
    Store(self, 0x00, NFS_AT(rdata_008AA638, 0x188));
    Store(self, 0x08, NFS_AT(rdata_008AA638, 0x180));
    Store(self, 0x2c, NFS_AT(rdata_008AA638, 0xf0));
    Store(self, 0x38, NFS_AT(rdata_008AA638, 0xd4));
    Store(self, 0x40, NFS_AT(rdata_008AA638, 0xb8));
    Store(work.heldMember, 0, NFS_AT(rdata_008AA638, 0x19c));
    work.frame->credit = 0;
    Store(work.heldMember, 0, NFS_AT(explosionPhysicsRegistrationDispatch));
    CodeAt<MemberDestroy>(0x0067ae10u)(Part(work.heldMember, 8));
    RemoveMember(work.heldMember);
    work.frame->credit = -1;
    PhysicsObject::Destroy(self);
}
void ExplosionPhysicsObject::ReleaseDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    if (work.frame->credit < 0) return;
    work.frame->credit = -1;
    // The sole native action reads actual savedSelf; it has no null guard.
    PhysicsObject::Destroy(work.frame->savedSelf);
}
void ExplosionPhysicsObject::DestroyIncoming(
        ExplosionPhysicsObject* self, DestructionFrame* frame) {
    static_assert(sizeof(DestructionFrame) == 16);
    static_assert(offsetof(DestructionFrame, credit) == 12);
    Destruction work{self, frame, Part(self, 0xac)};
    platform::RunWithRuntimeCleanup(RunDestruction, ReleaseDestruction, &work);
}
void ExplosionPhysicsObject::Destroy(ExplosionPhysicsObject* self) {
    DestructionFrame frame;
    frame.credit = -1;
    DestroyIncoming(self, &frame);
}
void NFS_THISCALL ExplosionPhysicsObject::DestroyEntry(void*) {
    // Native savedSelf/state E-16/E-4 and savedESI/EDI E-20/E-24 are real
    // stores. Scalar delete consumes the actual restored ESI after this call.
    asm volatile(
        "sub $12,%%esp\n\t.cfi_def_cfa_offset 16\n\tmovl $-1,8(%%esp)\n\t"
        "push %%ecx\n\t.cfi_def_cfa_offset 20\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 24\n\t.cfi_offset 6,-24\n\tmov %%ecx,%%esi\n\t"
        "push %%edi\n\t.cfi_def_cfa_offset 28\n\t.cfi_offset 7,-28\n\tlea 172(%%esi),%%edi\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 32\n\t.cfi_offset 5,-32\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 12(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,28\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_def_cfa_offset 24\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 20\n\t"
        "add $16,%%esp\n\t.cfi_def_cfa_offset 4\n\tret"
        : : [body] "i"(&ExplosionPhysicsObject::DestroyIncoming) : "memory");
}
ExplosionPhysicsObject* ExplosionPhysicsObject::DeleteIncoming(
        ExplosionPhysicsObject* self, const volatile unsigned char* flags) {
    if ((*flags & 1u) != 0 && self != nullptr) {
        reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool))->Free(self, 0xd8, nullptr);
    }
    return self;
}
ExplosionPhysicsObject* ExplosionPhysicsObject::Delete(ExplosionPhysicsObject* self, unsigned flags) {
    return DeleteEntry(self, flags);
}
ExplosionPhysicsObject* NFS_THISCALL ExplosionPhysicsObject::DeleteEntry(void*, unsigned) {
    // Preserve native destructor E=scalarE-8, then pass the original flags
    // cell and the restored ESI into a private aligned host call packet.
    asm volatile(
        "push %%esi\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[destroy]\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 12\n\t.cfi_offset 5,-12\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 12(%%ebp),%%eax\n\tpush %%eax\n\tpush %%esi\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,8\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 4\n\tret $4"
        : : [destroy] "i"(&ExplosionPhysicsObject::DestroyEntry),
            [body] "i"(&ExplosionPhysicsObject::DeleteIncoming) : "memory");
}
#define DELETE_FACE(Name, Offset) \
ExplosionPhysicsObject* NFS_THISCALL ExplosionPhysicsObject::Name(void*, unsigned) { \
    asm volatile("sub $" #Offset ",%%ecx\n\tjmp %P[entry]" \
        : : [entry] "i"(&ExplosionPhysicsObject::DeleteEntry) : "memory"); \
}
DELETE_FACE(DeleteFrom08, 8)
DELETE_FACE(DeleteFrom2c, 44)
DELETE_FACE(DeleteFrom38, 56)
DELETE_FACE(DeleteFrom40, 64)
DELETE_FACE(DeleteFromAc, 172)
#undef DELETE_FACE
} // namespace nfs::car
NFS_BIND_CODE(0x006875f0, nfs::car::ExplosionPhysicsObject::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x006875f0, nfs::car::ExplosionPhysicsObject::DestroyEntry);
NFS_BIND_CODE(0x00688ff0, nfs::car::ExplosionPhysicsObject::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00688ff0, nfs::car::ExplosionPhysicsObject::DeleteEntry);
NFS_BIND_CODE(0x00687580, nfs::car::ExplosionPhysicsObject::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x00687580, nfs::car::ExplosionPhysicsObject::DeleteFrom08);
NFS_BIND_CODE(0x00687590, nfs::car::ExplosionPhysicsObject::DeleteFrom2c);
NFS_DIAGNOSTIC_CODE(0x00687590, nfs::car::ExplosionPhysicsObject::DeleteFrom2c);
NFS_BIND_CODE(0x006875a0, nfs::car::ExplosionPhysicsObject::DeleteFrom38);
NFS_DIAGNOSTIC_CODE(0x006875a0, nfs::car::ExplosionPhysicsObject::DeleteFrom38);
NFS_BIND_CODE(0x006875b0, nfs::car::ExplosionPhysicsObject::DeleteFrom40);
NFS_DIAGNOSTIC_CODE(0x006875b0, nfs::car::ExplosionPhysicsObject::DeleteFrom40);
NFS_BIND_CODE(0x006875c0, nfs::car::ExplosionPhysicsObject::DeleteFromAc);
NFS_DIAGNOSTIC_CODE(0x006875c0, nfs::car::ExplosionPhysicsObject::DeleteFromAc);
