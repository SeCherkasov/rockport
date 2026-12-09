#include "core/original_data/shared/registered_physics_dispatch.h"
#include "game/car/physics/smackable_physics_object.h"
#include "game/car/physics/physicsobject.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/pools/fast_memory.h"
#include "game/sim/object.h"
#include "game/stl/algorithms/sortedmap.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::array { void NFS_THISCALL UnregisterOwner(void*); }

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
void CreditByte(volatile int& credit, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(&credit) = value;
}
using MemberDestroy = void NFS_THISCALL(void*);
using DropReference = void NFS_THISCALL(void*, volatile unsigned*);
using DetachSource = void NFS_THISCALL(void*, void*);
using DeleteAttachment = void NFS_THISCALL(void*, unsigned);
using RemoveListener = void(void*);

#define LIFETIME_ENTER \
    "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t" \
    "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
#define LIFETIME_LEAVE \
    "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"

// Native686EDF has already pushed &key before overwriting that actual cell.
__attribute__((naked, noipa)) void DropSecondReference(void*, volatile unsigned*, unsigned) {
    asm volatile(LIFETIME_ENTER "and $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 12(%%ebp),%%edx\n\tpush %%edx\n\tmov 16(%%ebp),%%eax\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov %%eax,(%%edx)\n\t"
        "call " NFS_ASM_CODE(6834912) "\n\t" LIFETIME_LEAVE : : : "memory");
}
// Each native removal pushes the node before retiring just the low credit BYTE.
__attribute__((naked, noipa)) void RemoveNode(void*, volatile int*, unsigned) {
    asm volatile(LIFETIME_ENTER "and $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 8(%%ebp),%%edx\n\tmovl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",(%%edx)\n\t"
        "mov 4(%%edx),%%ecx\n\tpush %%edx\n\tmov 12(%%ebp),%%edx\n\t"
        "mov 16(%%ebp),%%eax\n\tmovb %%al,(%%edx)\n\tcall %P[remove]\n\t"
        LIFETIME_LEAVE : : [remove] "i"(&stl::SortedRemoveValue8) : "memory");
}
}

struct SmackableInterfaceAc;
__attribute__((naked, noipa)) unsigned char NFS_THISCALL SmackableAcDefaultSlot1(
    const SmackableInterfaceAc*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

struct SmackablePhysicsObject::DestructionFrame {
    void* volatile temporaryC8;             // E-40
    void* volatile temporaryC0;             // E-36
    void* volatile temporaryD0;             // E-32
    void* volatile temporaryB4;             // E-28
    void* volatile temporaryAc;             // E-24
    volatile unsigned key;                 // E-20
    SmackablePhysicsObject* volatile savedSelf; // E-16
    unsigned unk_1c;
    unsigned unk_20;
    volatile int credit;                   // E-4
};
struct SmackablePhysicsObject::Destruction {
    SmackablePhysicsObject* self;
    DestructionFrame* frame;
    void* heldAc;
    void* heldB4;
    void* heldC0;
    int retiring;
};

void SmackablePhysicsObject::RestoreDestructionTables(Destruction& work) {
    auto* const self = work.self;
    work.frame->savedSelf = self;
    Store(self, 0x00, NFS_AT(rdata_008AA638, 0x98));
    Store(self, 0x08, NFS_AT(rdata_008AA638, 0x90));
    Store(self, 0x2c, NFS_AT(rdata_008AA638));
    Store(self, 0x38, NFS_AT(rdata_008AA518, 0x100));
    Store(self, 0x40, NFS_AT(rdata_008AA518, 0xe4));
    Store(work.heldAc, 0, NFS_AT(rdata_008AA518, 0xdc));
    Store(work.heldB4, 0, NFS_AT(rdata_008AA518, 0xc0));
    Store(self, 0xbc, NFS_AT(rdata_008AA518, 0xbc));
    Store(work.heldC0, 0, NFS_AT(rdata_008AA518, 0xb4));
    Store(self, 0xc8, NFS_AT(rdata_008AA518, 0xac));
    work.frame->credit = 7;
    Read<MemberDestroy*>(reinterpret_cast<void*>(NFS_AT(rdata_008AA638, 0x1c)))(Part(self, 0x2c));
}
void SmackablePhysicsObject::ReleaseOwnedResources(Destruction& work) {
    auto* const self = work.self;
    void* const attachment = Read<void*>(self, 0xa8);
    if (attachment != nullptr) {
        void* const table = Read<void*>(attachment);
        Read<DeleteAttachment*>(table)(attachment, 1);
        Store<void*>(self, 0xa8, nullptr);
    }
    void* const task = Read<void*>(self, 0x10c);
    if (task != nullptr) {
        reinterpret_cast<sim::SimObject*>(self)->RemoveTask(task);
        Store<void*>(self, 0x10c, nullptr);
    }
    void* const source = Read<void*>(self, 0x104);
    if (source != nullptr) {
        CodeAt<DetachSource>(0x006697c0u)(Part(self, 0x2c), source);
        Store<void*>(self, 0x104, nullptr);
    }
    work.frame->key = Read<unsigned>(reinterpret_cast<void*>(NFS_AT(bss_0092C5D0)));
    CodeAt<DropReference>(0x00684ae0u)(self, &work.frame->key);
    const unsigned secondKey = Read<unsigned>(reinterpret_cast<void*>(NFS_AT(bss_0092C5E0)));
    DropSecondReference(self, &work.frame->key, secondKey);
    CodeAt<RemoveListener>(0x006f8180u)(Part(self, 0xbc));
    CreditByte(work.frame->credit, 6);
    attrib::HandleRelease(reinterpret_cast<attrib::CollectionHandle*>(Part(self, 0x128)));
    CreditByte(work.frame->credit, 5);
    attrib::HandleRelease(reinterpret_cast<attrib::CollectionHandle*>(Part(self, 0xd0)));
}
void SmackablePhysicsObject::ReleaseRegisteredInterfaces(Destruction& work) {
    RemoveNode(Part(work.self, 0xc8), &work.frame->credit, 4);
    RemoveNode(work.heldC0, &work.frame->credit, 3);
    array::UnregisterOwner(Part(work.self, 0xd0));
    // The native normal path deliberately skips credit2 here.
    RemoveNode(work.heldB4, &work.frame->credit, 1);
    CreditByte(work.frame->credit, 0);
    Store(work.heldAc, 0, NFS_AT(smackablePhysicsRegistrationDispatch));
    CodeAt<MemberDestroy>(0x0067aec0u)(Part(work.heldAc, 8));
    Store(work.heldAc, 0, NFS_AT(sharedUnitAndBaseInterface, 4));
    void* const registry = Read<void*>(work.heldAc, 4);
    stl::SortedRemoveValue8(registry, work.heldAc);
    work.frame->credit = -1;
    PhysicsObject::Destroy(work.self);
}
void SmackablePhysicsObject::RunDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    RestoreDestructionTables(work);
    ReleaseOwnedResources(work);
    ReleaseRegisteredInterfaces(work);
}
void SmackablePhysicsObject::ReleaseDestructionCredit(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    auto& frame = *work.frame;
    if (work.retiring == 0) {
        PhysicsObject::Destroy(frame.savedSelf);
        return;
    }
    if (work.retiring >= 6) {
        void* const member = Part(frame.savedSelf, work.retiring == 7 ? 0x128 : 0xd0);
        attrib::HandleRelease(reinterpret_cast<attrib::CollectionHandle*>(member));
        return;
    }
    // Native funclets test savedSelf, then reread it on the non-null branch.
    // Their temporary pointers occupy five distinct actual frame cells.
    void* volatile* temporary;
    unsigned offset;
    MemberDestroy* action;
    switch (work.retiring) {
    case 1: temporary = &frame.temporaryAc; offset = 0xac; action = CodeAt<MemberDestroy>(0x0067ea40u); break;
    case 2: temporary = &frame.temporaryB4; offset = 0xb4; action = CodeAt<MemberDestroy>(0x00667da0u); break;
    case 3: temporary = &frame.temporaryD0; offset = 0xd0; action = array::UnregisterOwner; break;
    case 4: temporary = &frame.temporaryC0; offset = 0xc0; action = CodeAt<MemberDestroy>(0x00668100u); break;
    default: temporary = &frame.temporaryC8; offset = 0xc8; action = CodeAt<MemberDestroy>(0x00668450u); break;
    }
    if (frame.savedSelf != nullptr) *temporary = Part(frame.savedSelf, offset);
    else *temporary = nullptr;
    action(*temporary);
}
void SmackablePhysicsObject::ReleaseDestruction(void* payload) {
    auto& work = *static_cast<Destruction*>(payload);
    const int credit = work.frame->credit;
    if (credit < 0) return;
    work.retiring = credit;
    work.frame->credit = credit - 1;
    // Each action is protected by the remaining credits, including a throwing
    // release. Normal completion already disarmed the actual native state.
    platform::RunWithRuntimeCleanup(ReleaseDestructionCredit, ReleaseDestruction, payload);
}
void SmackablePhysicsObject::DestroyIncoming(SmackablePhysicsObject* self, DestructionFrame* frame) {
    static_assert(sizeof(DestructionFrame) == 40);
    static_assert(offsetof(DestructionFrame, savedSelf) == 24);
    static_assert(offsetof(DestructionFrame, credit) == 36);
    Destruction work{self, frame, Part(self, 0xac), Part(self, 0xb4), Part(self, 0xc0), -1};
    platform::RunWithRuntimeCleanup(RunDestruction, ReleaseDestruction, &work);
}
void SmackablePhysicsObject::Destroy(SmackablePhysicsObject* self) {
    DestructionFrame frame;
    frame.credit = -1;
    DestroyIncoming(self, &frame);
}
void NFS_THISCALL SmackablePhysicsObject::DestroyEntry(void*) {
    // Store and restore the four native saved-register cells. In particular,
    // callbacks can change E-52: its restored ESI is consumed by scalar delete.
    // The extra host EBP cell below E-56 is only a stable CFA anchor.
    asm volatile("sub $40,%%esp\n\t.cfi_def_cfa_offset 44\n\tmovl $-1,36(%%esp)\n\t"
        "push %%ebx\n\t.cfi_def_cfa_offset 48\n\t.cfi_offset 3,-48\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 52\n\t.cfi_offset 5,-52\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 56\n\t.cfi_offset 6,-56\n\tmov %%ecx,%%esi\n\t"
        "push %%edi\n\t.cfi_def_cfa_offset 60\n\t.cfi_offset 7,-60\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 64\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 20(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tadd $4,%%esp\n\t.cfi_def_cfa 4,60\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\t.cfi_def_cfa_offset 56\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 52\n\t"
        "pop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa_offset 48\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_def_cfa_offset 44\n\t"
        "add $40,%%esp\n\t.cfi_def_cfa_offset 4\n\tret"
        : : [body] "i"(&SmackablePhysicsObject::DestroyIncoming) : "memory");
}
SmackablePhysicsObject* SmackablePhysicsObject::DeleteIncoming(
        SmackablePhysicsObject* self, const volatile unsigned char* flags) {
    if ((*flags & 1u) != 0 && self != nullptr) {
        reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool))->Free(self, 0x14c, nullptr);
    }
    return self;
}
SmackablePhysicsObject* SmackablePhysicsObject::Delete(SmackablePhysicsObject* self, unsigned flags) {
    return DeleteEntry(self, flags);
}
SmackablePhysicsObject* NFS_THISCALL SmackablePhysicsObject::DeleteEntry(void*, unsigned) {
    // The direct destructor call sees native E = scalar E-8, before any
    // private aligned host frame exists. The scalar flag remains at original S4.
    asm volatile("push %%esi\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 6,-8\n\t"
        "mov %%ecx,%%esi\n\tcall %P[destroy]\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 12\n\t.cfi_offset 5,-12\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 12(%%ebp),%%eax\n\tpush %%eax\n\tpush %%esi\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,8\n\t"
        "pop %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 4\n\tret $4"
        : : [destroy] "i"(&SmackablePhysicsObject::DestroyEntry),
            [body] "i"(&SmackablePhysicsObject::DeleteIncoming) : "memory");
}
#define DELETE_FACE(Name, Offset) \
SmackablePhysicsObject* NFS_THISCALL SmackablePhysicsObject::Name(void*, unsigned) { \
    asm volatile("sub $" #Offset ",%%ecx\n\tjmp %P[entry]" \
        : : [entry] "i"(&SmackablePhysicsObject::DeleteEntry) : "memory"); \
}
DELETE_FACE(DeleteFrom08, 8)
DELETE_FACE(DeleteFrom2c, 44)
DELETE_FACE(DeleteFrom38, 56)
DELETE_FACE(DeleteFrom40, 64)
DELETE_FACE(DeleteFromAc, 172)
DELETE_FACE(DeleteFromB4, 180)
DELETE_FACE(DeleteFromC0, 192)
DELETE_FACE(DeleteFromC8, 200)
#undef DELETE_FACE
#undef LIFETIME_ENTER
#undef LIFETIME_LEAVE
} // namespace nfs::car
NFS_BIND_CODE(0x00686de0, nfs::car::SmackablePhysicsObject::DestroyEntry);
NFS_DIAGNOSTIC_CODE(0x00686de0, nfs::car::SmackablePhysicsObject::DestroyEntry);
NFS_BIND_CODE(0x00688ea0, nfs::car::SmackablePhysicsObject::DeleteEntry);
NFS_DIAGNOSTIC_CODE(0x00688ea0, nfs::car::SmackablePhysicsObject::DeleteEntry);
NFS_BIND_CODE(0x00687030, nfs::car::SmackablePhysicsObject::DeleteFrom08);
NFS_DIAGNOSTIC_CODE(0x00687030, nfs::car::SmackablePhysicsObject::DeleteFrom08);
NFS_BIND_CODE(0x00687040, nfs::car::SmackablePhysicsObject::DeleteFrom2c);
NFS_DIAGNOSTIC_CODE(0x00687040, nfs::car::SmackablePhysicsObject::DeleteFrom2c);
NFS_BIND_CODE(0x00687050, nfs::car::SmackablePhysicsObject::DeleteFrom38);
NFS_DIAGNOSTIC_CODE(0x00687050, nfs::car::SmackablePhysicsObject::DeleteFrom38);
NFS_BIND_CODE(0x00687060, nfs::car::SmackablePhysicsObject::DeleteFrom40);
NFS_DIAGNOSTIC_CODE(0x00687060, nfs::car::SmackablePhysicsObject::DeleteFrom40);
NFS_BIND_CODE(0x00687070, nfs::car::SmackablePhysicsObject::DeleteFromAc);
NFS_DIAGNOSTIC_CODE(0x00687070, nfs::car::SmackablePhysicsObject::DeleteFromAc);
NFS_BIND_CODE(0x00687080, nfs::car::SmackablePhysicsObject::DeleteFromB4);
NFS_DIAGNOSTIC_CODE(0x00687080, nfs::car::SmackablePhysicsObject::DeleteFromB4);
NFS_BIND_CODE(0x006870b0, nfs::car::SmackablePhysicsObject::DeleteFromC0);
NFS_DIAGNOSTIC_CODE(0x006870b0, nfs::car::SmackablePhysicsObject::DeleteFromC0);
NFS_BIND_CODE(0x006870c0, nfs::car::SmackablePhysicsObject::DeleteFromC8);
NFS_DIAGNOSTIC_CODE(0x006870c0, nfs::car::SmackablePhysicsObject::DeleteFromC8);

NFS_BIND_CODE(0x00686fb0, nfs::car::SmackableAcDefaultSlot1);
NFS_DIAGNOSTIC_CODE(0x00686fb0, nfs::car::SmackableAcDefaultSlot1);
