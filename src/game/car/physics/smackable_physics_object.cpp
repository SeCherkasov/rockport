#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/original_data/shared/registered_physics_dispatch.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/car/vehicles/vehicle_runtime_names.h"
#include "game/sim/original_data/owned_record_names.h"
#include "game/sim/physics_runtime_symbols.h"
#include "game/car/physics/model_lifetime.h"
#include "game/math/vectors/vector_constants.h"
#include "game/sim/registered_interface.h"
#include "game/car/physics/smackable_physics_object.h"
#include "platform/debug_break.h"
#include "game/car/physics/physicsobject.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/attrib/instances/default_value.h"
#include "game/memory/pools/fast_memory.h"
#include "game/math/legacy/rawmath.h"
#include "game/sim/object.h"
#include "game/sim/rigid_body_budget.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "game/attrib/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::message {
unsigned* SmackableParams_TypeName(unsigned*);
unsigned* RBSimpleParams_TypeName(unsigned*);
unsigned* RBComplexParams_TypeName(unsigned*);
}
namespace nfs::stl {
void* NFS_THISCALL SortedInsert8(void*, unsigned, const void*);
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}
namespace nfs::array {
bool ShedUnderLimit(void*, unsigned char);
void NFS_THISCALL UnregisterOwner(void*);
}
namespace nfs::attrib { void NFS_THISCALL PublishRatio_66a200(void*); }
namespace nfs::sim {
void* NFS_THISCALL Sim_Object_AddTask(void*, const unsigned*, float, float, unsigned);
}
namespace nfs::car {
bool AnyActive_684db0();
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
void* Pointer(unsigned word) { return reinterpret_cast<void*>(word); }
unsigned Address(const volatile void* pointer) { return reinterpret_cast<unsigned>(pointer); }
void CreditByte(volatile int& credit, unsigned char value) {
    *reinterpret_cast<volatile unsigned char*>(&credit) = value;
}
using BoundInitialize = void NFS_THISCALL(void*, void*);
using MemberInitialize = void NFS_THISCALL(void*);
using MemberDestroy = void NFS_THISCALL(void*);
using FindReference = void* NFS_THISCALL(void*, void*, int);
using AdoptReference = void NFS_THISCALL(void*, void*);
using Listen = void(void*, void*, const char*);
using BindCopy = attrib::CollectionHandle* NFS_THISCALL(
    attrib::CollectionHandle*, const attrib::CollectionHandle*);
using OwnerReply = void* NFS_THISCALL(void*);
using OwnerNotice = void NFS_THISCALL(void*);

#define SMACKABLE_ENTER \
    "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t" \
    "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
#define SMACKABLE_LEAVE \
    "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"

// Kind is called while the base's last argument is pending. The actual S8
// is read after that callback, and savedSelf is the original E-70 cell.
__attribute__((naked, noipa)) void InitializeBase(void*, void*, volatile unsigned*) {
    asm volatile(SMACKABLE_ENTER
        "push %%ebx\n\t.cfi_offset 3,-12\n\tpush %%esi\n\t.cfi_offset 6,-16\n\t"
        "push %%edi\n\t.cfi_offset 7,-20\n\tand $-16,%%esp\n\t"
        "mov 8(%%ebp),%%edi\n\tmov 12(%%ebp),%%ebx\n\tmov 16(%%ebp),%%esi\n\t"
        "mov 16(%%esi),%%ecx\n\tmov (%%ecx),%%eax\n\tsub $12,%%esp\n\tpush $10\n\t"
        "mov %%edi,(%%ebx)\n\tcall *12(%%eax)\n\t"
        "mov 4(%%esi),%%ecx\n\tpop %%edx\n\tadd $12,%%esp\n\tpush %%edx\n\tpush %%eax\n\tpush $2\n\tpush %%ecx\n\t"
        "mov %%edi,%%ecx\n\tcall %P[base]\n\t"
        "mov -12(%%ebp),%%edi\n\t.cfi_restore 7\n\tmov -8(%%ebp),%%esi\n\t.cfi_restore 6\n\t"
        "mov -4(%%ebp),%%ebx\n\t.cfi_restore 3\n\t" SMACKABLE_LEAVE
        : : [base] "i"(&PhysicsObject::InitializeFromRecord) : "memory");
}
// SortedInsert receives its pending value/key before the node's two stores.
__attribute__((naked, noipa)) void InstallNode(void*, void*, unsigned, unsigned) {
    asm volatile(SMACKABLE_ENTER "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "mov 12(%%ebp),%%edx\n\tpush %%edx\n\tpush 16(%%ebp)\n\t"
        "mov 8(%%ebp),%%ecx\n\tmovl $" NFS_ASM_AT(sharedUnitAndBaseInterface, +0x4, 0x00890970) ",(%%edx)\n\t"
        "mov %%ecx,4(%%edx)\n\tcall %P[insert]\n\t"
        "mov 12(%%ebp),%%edx\n\tmov 20(%%ebp),%%eax\n\tmov %%eax,(%%edx)\n\t" SMACKABLE_LEAVE
        : : [insert] "i"(&stl::SortedInsert8) : "memory");
}
// The instance argument is pending when credit5 and the derived tables appear.
__attribute__((naked, noipa)) void InstallInstance(void*, void*, volatile int*) {
    asm volatile(SMACKABLE_ENTER "push %%ebx\n\t.cfi_offset 3,-12\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\tmov 8(%%ebp),%%ebx\n\tpush 12(%%ebp)\n\t"
        "mov 16(%%ebp),%%edx\n\tmovb $5,(%%edx)\n\t"
        "movl $" NFS_ASM_AT(rdata_008AA638, +0x98, 0x008aa6d0) ",(%%ebx)\n\t"
        "movl $" NFS_ASM_AT(rdata_008AA638, +0x90, 0x008aa6c8) ",8(%%ebx)\n\t"
        "movl $" NFS_ASM_AT(rdata_008AA638, +0x0, 0x008aa638) ",44(%%ebx)\n\t"
        "movl $" NFS_ASM_AT(rdata_008AA518, +0x100, 0x008aa618) ",56(%%ebx)\n\t"
        "movl $" NFS_ASM_AT(rdata_008AA518, +0xe4, 0x008aa5fc) ",64(%%ebx)\n\t"
        "movl $" NFS_ASM_AT(rdata_008AA518, +0xdc, 0x008aa5f4) ",172(%%ebx)\n\t"
        "movl $" NFS_ASM_AT(rdata_008AA518, +0xbc, 0x008aa5d4) ",188(%%ebx)\n\t"
        "movl $" NFS_ASM_AT(rdata_008AA518, +0xac, 0x008aa5c4) ",200(%%ebx)\n\t"
        "lea 208(%%ebx),%%ecx\n\tcall " NFS_ASM_CODE(6723856) "\n\t"
        "mov -4(%%ebp),%%ebx\n\t.cfi_restore 3\n\t" SMACKABLE_LEAVE : : : "memory");
}
// The accepted ESI provider's ST0 goes directly to F4, with no F32 return copy.
__attribute__((naked, noipa)) void CaptureInitialScale(void*, void*) {
    asm volatile(SMACKABLE_ENTER "push %%esi\n\t.cfi_offset 6,-12\n\t"
        "and $-16,%%esp\n\tmov 12(%%ebp),%%esi\n\tcall " NFS_ASM_CODE(6724608) "\n\t"
        "mov 8(%%ebp),%%edx\n\tfstps 244(%%edx)\n\t"
        "mov -4(%%ebp),%%esi\n\t.cfi_restore 6\n\t" SMACKABLE_LEAVE : : : "memory");
}
__attribute__((naked, noipa)) void* InitialValue(void*, void*) {
    asm volatile(SMACKABLE_ENTER "and $-16,%%esp\n\tsub $8,%%esp\n\tpush $0\n\tpush $0xb5c0dac8\n\t"
        "mov 12(%%ebp),%%ecx\n\tmov 8(%%ebp),%%edx\n\tmovl $0,248(%%edx)\n\t"
        "call " NFS_ASM_CODE(4540432) "\n\t" SMACKABLE_LEAVE : : : "memory");
}

// Own FP boundary6888DA..688A6C. Actual S28 is the signed-integer/sum/mass
// cell; actual S8/S12 become square/radius. FST keeps the wide X/Y/Z values;
// sqrt ST0 narrows only at actual S12. The scale lookup words are pending
// throughout the inertia calculation, whose three distinct F32 points remain.
__attribute__((naked, noipa)) void* MeasureBox(void*, void*, volatile unsigned*, void*) {
    asm volatile(SMACKABLE_ENTER
        "push %%ebx\n\t.cfi_offset 3,-12\n\tpush %%esi\n\t.cfi_offset 6,-16\n\t"
        "push %%edi\n\t.cfi_offset 7,-20\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 8(%%ebp),%%ebx\n\tmov 12(%%ebp),%%edi\n\tmov 16(%%ebp),%%esi\n\t"
        "mov 20(%%ebp),%%eax\n\tmovswl 16(%%eax),%%edx\n\tmovswl 18(%%eax),%%ecx\n\t"
        "movswl 20(%%eax),%%eax\n\tmov %%edx,24(%%esi)\n\tmovb $7,108(%%edi)\n\t"
        "fildl 24(%%esi)\n\tmov %%ecx,24(%%esi)\n\tfmuls " NFS_ASM_AT(earlySharedFloat0p001, +0x0, 0x00890d60) "\n\t"
        "fildl 24(%%esi)\n\tmov %%eax,24(%%esi)\n\tfmuls " NFS_ASM_AT(earlySharedFloat0p001, +0x0, 0x00890d60) "\n\t"
        "fstps 20(%%edi)\n\tfildl 24(%%esi)\n\tfmuls " NFS_ASM_AT(earlySharedFloat0p001, +0x0, 0x00890d60) "\n\tfstps 24(%%edi)\n\t"
        "fcoms " NFS_ASM_AT(sharedFloat0p025, +0x0, 0x008916cc) "\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjz 1f\n\t"
        "fstp %%st(0)\n\tflds " NFS_ASM_AT(sharedFloat0p025, +0x0, 0x008916cc) "\n\t1: fsts 16(%%edi)\n\t"
        "flds 20(%%edi)\n\tfcomps " NFS_ASM_AT(sharedFloat0p025, +0x0, 0x008916cc) "\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjnz 2f\n\t"
        "flds 20(%%edi)\n\tjmp 3f\n\t2: flds " NFS_ASM_AT(sharedFloat0p025, +0x0, 0x008916cc) "\n\t3: fsts 20(%%edi)\n\t"
        "flds 24(%%edi)\n\tfcomps " NFS_ASM_AT(sharedFloat0p025, +0x0, 0x008916cc) "\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjnz 4f\n\t"
        "flds 24(%%edi)\n\tjmp 5f\n\t4: flds " NFS_ASM_AT(sharedFloat0p025, +0x0, 0x008916cc) "\n\t5: fsts 24(%%edi)\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfld %%st(2)\n\tfmul %%st(3),%%st\n\t"
        "faddp %%st,%%st(1)\n\tfld %%st(3)\n\tfmul %%st(4),%%st\n\tfaddp %%st,%%st(1)\n\t"
        "fstps 24(%%esi)\n\tpush 24(%%esi)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\tfstp %%st(0)\n\t"
        "call %P[root]\n\tfstps 8(%%esi)\n\tmov 216(%%ebx),%%eax\n\tflds 24(%%edi)\n\t"
        "mov 20(%%eax),%%eax\n\tfadd %%st,%%st(0)\n\tmov %%eax,24(%%esi)\n\tflds 20(%%edi)\n\t"
        "add $16,%%esp\n\tfadd %%st,%%st(0)\n\tsub $8,%%esp\n\tpush $0\n\tflds 16(%%edi)\n\t"
        "push $0xfb19212f\n\tfadd %%st,%%st(0)\n\tlea 208(%%ebx),%%ecx\n\t"
        "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfstps 4(%%esi)\n\tfstp %%st(0)\n\t"
        "fld %%st(0)\n\tfmulp %%st,%%st(1)\n\tfld %%st(1)\n\tfmul %%st(2),%%st\n\t"
        "fld %%st(0)\n\tfadd %%st(2),%%st\n\tfmuls " NFS_ASM_AT(rdata_008A939C, +0x0, 0x008a939c) "\n\tfstps 4(%%edi)\n\t"
        "fadds 4(%%esi)\n\tfmuls " NFS_ASM_AT(rdata_008A939C, +0x0, 0x008a939c) "\n\tfstps 8(%%edi)\n\t"
        "fadds 4(%%esi)\n\tfmuls " NFS_ASM_AT(rdata_008A939C, +0x0, 0x008a939c) "\n\tfstp %%st(1)\n\t"
        "flds 4(%%edi)\n\tfmuls 24(%%esi)\n\tflds 8(%%edi)\n\tfmuls 24(%%esi)\n\tfstps 8(%%edi)\n\t"
        "fxch %%st(1)\n\tfmuls 24(%%esi)\n\tfstps 12(%%edi)\n\tfadd %%st,%%st(0)\n\tfstps 4(%%edi)\n\t"
        "flds 8(%%edi)\n\tfadd %%st,%%st(0)\n\tfstps 8(%%edi)\n\tflds 12(%%edi)\n\tfadd %%st,%%st(0)\n\tfstps 12(%%edi)\n\t"
        "call " NFS_ASM_CODE(4540432) "\n\tadd $8,%%esp\n\t"
        "mov -12(%%ebp),%%edi\n\t.cfi_restore 7\n\tmov -8(%%ebp),%%esi\n\t.cfi_restore 6\n\t"
        "mov -4(%%ebp),%%ebx\n\t.cfi_restore 3\n\t" SMACKABLE_LEAVE
        : : [root] "i"(&math::SquareRootRaw) : "memory");
}
// All three scale words are read first. The final two stores intervene
// between the first FCOMP and FNSTSW, as in688A75..688A93.
__attribute__((naked, noipa)) void ScaleInertia(void*, const void*) {
    asm volatile(SMACKABLE_ENTER "mov 8(%%ebp),%%edx\n\tmov 12(%%ebp),%%eax\n\t"
        "push %%ebx\n\t.cfi_offset 3,-12\n\tpush %%esi\n\t.cfi_offset 6,-16\n\t"
        "mov (%%eax),%%ecx\n\tmov 4(%%eax),%%ebx\n\tmov 8(%%eax),%%esi\n\t"
        "mov %%ecx,28(%%edx)\n\tflds 28(%%edx)\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "mov %%esi,36(%%edx)\n\tmov %%ebx,32(%%edx)\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjnz 1f\n\t"
        "flds 4(%%edx)\n\tfmuls 28(%%edx)\n\tfstps 4(%%edx)\n\t1: flds 32(%%edx)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjnz 2f\n\t"
        "flds 8(%%edx)\n\tfmuls 32(%%edx)\n\tfstps 8(%%edx)\n\t2: flds 36(%%edx)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjnz 3f\n\t"
        "flds 12(%%edx)\n\tfmuls 36(%%edx)\n\tfstps 12(%%edx)\n\t3:"
        "mov -8(%%ebp),%%esi\n\t.cfi_restore 6\n\tmov -4(%%ebp),%%ebx\n\t.cfi_restore 3\n\t"
        SMACKABLE_LEAVE : : : "memory");
}

// The accepted684BB0 boundary receives two pointers plus four raw words.
__attribute__((naked, noipa)) void CreateBody(void*, const volatile unsigned*) {
    asm volatile(SMACKABLE_ENTER "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "mov 12(%%ebp),%%edx\n\tpush 20(%%edx)\n\tpush 16(%%edx)\n\tpush 12(%%edx)\n\t"
        "push 8(%%edx)\n\tpush 4(%%edx)\n\tpush (%%edx)\n\tmov 8(%%ebp),%%ecx\n\t"
        "call " NFS_ASM_CODE(6835120) "\n\t" SMACKABLE_LEAVE : : : "memory");
}
// TypeName has a pending result pointer before hash/scope replace S16/S24.
__attribute__((naked, noipa)) void SimpleTypeName(void*, volatile unsigned*, unsigned, unsigned) {
    asm volatile(SMACKABLE_ENTER "and $-16,%%esp\n\tsub $12,%%esp\n\tpush 8(%%ebp)\n\t"
        "mov 12(%%ebp),%%edx\n\tmov 16(%%ebp),%%eax\n\tmov %%eax,12(%%edx)\n\t"
        "mov 20(%%ebp),%%eax\n\tmov %%eax,20(%%edx)\n\tcall %P[name]\n\t" SMACKABLE_LEAVE
        : : [name] "i"(&message::RBSimpleParams_TypeName) : "memory");
}
__attribute__((naked, noipa)) void* PublishTask(void*, volatile unsigned*, unsigned) {
    asm volatile(SMACKABLE_ENTER "and $-16,%%esp\n\tpush $0\n\tpush $0\n\tpush $0x3dcccccd\n\t"
        "push 12(%%ebp)\n\tmov 8(%%ebp),%%ecx\n\tmov 12(%%ebp),%%edx\n\t"
        "mov 16(%%ebp),%%eax\n\tmov %%eax,(%%edx)\n\tcall %P[task]\n\t" SMACKABLE_LEAVE
        : : [task] "i"(&sim::Sim_Object_AddTask) : "memory");
}

// Factory's ordered comparison accepts > and unordered; < and == reject.
bool HasUsableMass(const void* base) {
    unsigned char accepted;
    asm volatile("flds 20(%1)\n\tfcomps " NFS_ASM_AT(sharedAttributeAndVehicleEpsilon, +0x0, 0x008a92d4) "\n\t"
        "fnstsw %%ax\n\ttestb $0x41,%%ah\n\tsetp %0"
        : "=qm"(accepted) : "r"(base) : "eax", "cc", "st", "memory");
    return accepted != 0;
}
// The type key is pending before the BYTE-only found cell is initialized.
__attribute__((naked, noipa)) void* FindFactoryType(void*, volatile unsigned*) {
    asm volatile(SMACKABLE_ENTER "and $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov 4(%%ecx),%%ecx\n\tpush $" NFS_ASM_CODE(6718512) "\n\t"
        "mov 12(%%ebp),%%edx\n\tmovb $0,(%%edx)\n\tcall %P[find]\n\t" SMACKABLE_LEAVE
        : : [find] "i"(&stl::SortedFindValue8) : "memory");
}
// Three raw BYTE-written words travel as DWORDs, without C++ normalization.
__attribute__((naked, noipa)) SmackablePhysicsObject* CallConstructor(void*, void*, void*) {
    asm volatile(SMACKABLE_ENTER "and $-16,%%esp\n\tsub $4,%%esp\n\t"
        "mov 12(%%ebp),%%edx\n\tpush 4(%%edx)\n\tpush (%%edx)\n\t"
        "mov 116(%%edx),%%eax\n\tpush 16(%%ebp)\n\tpush %%eax\n\tpush 32(%%edx)\n\t"
        "lea 8(%%edx),%%eax\n\tpush %%eax\n\tlea 128(%%edx),%%eax\n\tpush %%eax\n\t"
        "mov 8(%%ebp),%%ecx\n\tcall %P[ctor]\n\t" SMACKABLE_LEAVE
        : : [ctor] "i"(&SmackablePhysicsObject::ConstructEntry) : "memory");
}
#undef SMACKABLE_ENTER
#undef SMACKABLE_LEAVE
} // namespace

struct SmackablePhysicsObject::ConstructionFrame {
    SmackablePhysicsObject* volatile savedSelf; // E-70
    volatile unsigned inertia[3];             // E-6C
    volatile unsigned dimensions[3];          // E-60
    volatile unsigned scaleOrCursor[4];       // E-54
    volatile unsigned parameters[14];         // E-44; +0C is never written
    unsigned unk_64;
    unsigned unk_68;
    volatile int credit;                      // E-4
};
struct SmackablePhysicsObject::Construction {
    SmackablePhysicsObject* self;
    ConstructionFrame* frame;
    volatile unsigned* incoming;
    volatile unsigned* packet;                // E-98..E-81
    void* heldInstance;
    void* heldRecord;
    int retiring;
    volatile bool completed;
};
struct SmackablePhysicsObject::FactoryFrame {
    volatile unsigned gateOrName;             // E-CC; only low BYTE replaced
    volatile unsigned found;                  // E-C8; only low BYTE written
    attrib::CollectionHandle primary;         // E-C4
    void* volatile allocation;                // E-B0
    void* volatile picked;                    // E-AC
    unsigned unk_24[4];
    volatile unsigned request[19];            // E-98..E-4D, tail BYTE-only
    volatile unsigned matrix[16];             // E-4C..E-D
    unsigned unk_c0;
    unsigned unk_c4;
    volatile int credit;                      // E-4
};
struct SmackablePhysicsObject::Factory {
    FactoryFrame* frame;
    volatile unsigned* incoming;
    void* owner;
    unsigned char gate;
    unsigned char first;
    void* reply;
    int retiring;
};

void SmackablePhysicsObject::InitializeMembers(Construction& work) {
    void* const self = work.self;
    auto& frame = *work.frame;
    frame.credit = 0;
    void* com = self != nullptr ? Part(self, 0x10) : nullptr;
    CodeAt<BoundInitialize>(0x0067ea70u)(Part(self, 0xac), com);
    CreditByte(frame.credit, 1);
    com = self != nullptr ? Part(self, 0x10) : nullptr;
    InstallNode(com, Part(self, 0xb4), CodeAddress(0x00404ff0u), NFS_AT(vehicleDrawOwnerRegistrationDispatch));
    CreditByte(frame.credit, 2);
    Store(self, 0xbc, NFS_AT(sharedBaseCollisionListenerTable));
    CodeAt<MemberInitialize>(0x00675ff0u)(Part(self, 0xd0));
    CreditByte(frame.credit, 3);
    com = self != nullptr ? Part(self, 0x10) : nullptr;
    InstallNode(com, Part(self, 0xc0),
        sim::RegisteredInterface::Key<sim::RegisteredInterface::Kind::PhysicsObject>(), NFS_AT(physicsObjectRegistrationDispatch));
    CreditByte(frame.credit, 4);
    com = self != nullptr ? Part(self, 0x10) : nullptr;
    InstallNode(com, Part(self, 0xc8), CodeAddress(0x00668440u), NFS_AT(cinematicEnrollmentDispatch));
    Store(self, 0xb4, NFS_AT(rdata_008AA518, 0xc0));
    work.heldInstance = Pointer(work.incoming[1]);
    Store(self, 0xc0, NFS_AT(rdata_008AA518, 0xb4));
    InstallInstance(self, work.heldInstance, &frame.credit);
    CreditByte(frame.credit, 6);
}
void SmackablePhysicsObject::InitializeStorage(Construction& work) {
    void* const self = work.self;
    Store(self, 0xe4, 0u);
    Store(self, 0xe8, 0u);
    Store(self, 0xec, 0x3e000000u);
    Store(self, 0xf0, 0u);
    CaptureInitialScale(self, work.heldInstance);
    const void* value = InitialValue(self, work.heldInstance);
    if (value == nullptr) value = attrib::DefaultValuePtr(4);
    const unsigned raw = Read<unsigned>(value);
    const unsigned char fourth = Read<unsigned char>(work.incoming + 3);
    void* const source = Pointer(work.incoming[4]);
    work.heldRecord = Pointer(work.incoming[2]);
    Store(self, 0xfc, raw);
    const unsigned char last = Read<unsigned char>(work.incoming + 6);
    Store(self, 0x100, fourth);
    Store(self, 0x104, source);
    Store(self, 0x108, work.heldRecord);
    Store(self, 0x10c, 0u);
    Store(self, 0x110, static_cast<unsigned char>(0));
    Store(self, 0x111, last);
    Store(self, 0x114, 0u);
    Store(self, 0x118, 0u);
    Store(self, 0x11c, ::nfs::math::vectorConstants.ReadZeroVectorBits(0));
    Store(self, 0x120, ::nfs::math::vectorConstants.ReadZeroVectorBits(1));
    Store(self, 0x124, ::nfs::math::vectorConstants.ReadZeroVectorBits(2));
    void* const found = CodeAt<FindReference>(0x00674c40u)(Part(self, 0x128), Part(self, 0x2c), 0);
    CodeAt<AdoptReference>(0x00674d20u)(Part(self, 0x128), found);
    Store(self, 0x13c, ::nfs::math::vectorConstants.ReadZeroWord(0));
    Store(self, 0x140, ::nfs::math::vectorConstants.ReadZeroWord(1));
    Store(self, 0x144, ::nfs::math::vectorConstants.ReadZeroWord(2));
    Store(self, 0x148, ::nfs::math::vectorConstants.ReadZeroWord(3));
    const void* const scale = MeasureBox(self, work.frame, work.incoming, work.heldRecord);
    if (scale != nullptr) ScaleInertia(work.frame, scale);
}
namespace {
unsigned HashBody(const char* name, unsigned length, volatile unsigned* stale) {
    *stale = reinterpret_cast<unsigned>(name);
    const unsigned hash = ::nfs::HashString(name);
    // Accepted ordinary HashString returns the hash. The consumed native
    // pending-word length is explicit for these fixed, witnessed names.
    *stale = length;
    return hash;
}
}
void SmackablePhysicsObject::BuildPrimaryBodies(Construction& work) {
    auto& incoming = work.incoming;
    auto* const params = work.frame->parameters;
    if (Read<unsigned char>(incoming + 3) != 0) {
        const unsigned char last = Read<unsigned char>(work.self, 0x111);
        Store(incoming + 3, 0, static_cast<unsigned char>(0));
        if (last != 0) Store(incoming + 3, 0, static_cast<unsigned char>(1));
    } else Store(incoming + 3, 0, static_cast<unsigned char>(1));

    if (Read<unsigned char>(incoming + 5) != 0) {
        const unsigned hash = HashBody(reinterpret_cast<const char*>(NFS_AT(simpleRigidBodyFactoryName)), 15, work.packet + 5);
        const unsigned scope = Read<unsigned>(Pointer(NFS_AT(bss_0092C5E0)));
        work.packet[4] = Address(params);
        SimpleTypeName(const_cast<unsigned*>(params), incoming, hash, scope);
        const unsigned radius = incoming[2];
        params[2] = Address(params);
        const unsigned place = incoming[0];
        params[4] = place + 0x30;
        params[7] = place;
        const unsigned mass = incoming[6];
        params[5] = reinterpret_cast<unsigned>(::nfs::math::vectorConstants.zeroVector);
        params[6] = reinterpret_cast<unsigned>(::nfs::math::vectorConstants.zeroVector);
        const unsigned name = params[0];
        params[9] = mass;
        params[8] = radius;
        params[1] = 0xa6b47facu;
        work.packet[2] = name;
        work.packet[3] = params[1];
        const unsigned typePointer = params[2];
        incoming[6] = Address(work.packet + 2);
        work.packet[4] = typePointer;
        work.packet[1] = Address(incoming + 3);
        work.packet[0] = Address(incoming + 5);
        CreateBody(work.self, work.packet);
    } else {
        message::RBComplexParams_TypeName(const_cast<unsigned*>(params));
        const unsigned place = incoming[0];
        params[7] = place;
        params[2] = Address(params);
        const unsigned mass = incoming[6];
        params[4] = place + 0x30;
        params[9] = Address(work.frame->inertia);
        const unsigned char last = Read<unsigned char>(work.self, 0x111);
        params[5] = reinterpret_cast<unsigned>(::nfs::math::vectorConstants.zeroVector);
        params[6] = reinterpret_cast<unsigned>(::nfs::math::vectorConstants.zeroVector);
        params[8] = mass;
        const unsigned char flag = Read<unsigned char>(incoming + 3);
        params[1] = 0xa6b47facu;
        params[10] = Address(work.frame->dimensions);
        Store(params, 0x2c, flag);
        params[12] = Address(work.heldRecord);
        params[13] = 0;
        const char* const name = reinterpret_cast<const char*>(last != 0
            ? ::nfs::sim::kRigidBodyTypeName.Address() : NFS_AT(rdata_008AAA04));
        const unsigned hash = HashBody(name, last != 0 ? 9u : 11u, work.packet + 5);
        // Native branches differ in the order of the held scope read and hash
        // store; no callback intervenes, but both volatile orders stay explicit.
        if (last != 0) {
            const unsigned type = params[0];
            incoming[3] = hash;
            incoming[6] = Read<unsigned>(Pointer(NFS_AT(bss_0092C5E0)));
            work.packet[2] = type;
        } else {
            const unsigned scope = Read<unsigned>(Pointer(NFS_AT(bss_0092C5E0)));
            const unsigned type = params[0];
            incoming[3] = hash;
            incoming[6] = scope;
            work.packet[2] = type;
        }
        work.packet[3] = params[1];
        const unsigned typePointer = params[2];
        incoming[5] = Address(work.packet + 2);
        work.packet[4] = typePointer;
        work.packet[1] = Address(incoming + 3);
        work.packet[0] = Address(incoming + 6);
        CreateBody(work.self, work.packet);

        const unsigned effectsHash = HashBody(reinterpret_cast<const char*>(NFS_AT(rdata_008AA9F0)), 16, work.packet + 5);
        const unsigned effectsScope = Read<unsigned>(Pointer(NFS_AT(bss_0092C5D0)));
        incoming[3] = effectsHash;
        incoming[6] = effectsScope;
        work.packet[2] = 0;
        work.packet[3] = 0;
        work.packet[4] = 0;
        incoming[5] = Address(work.packet + 2);
        work.packet[1] = Address(incoming + 3);
        work.packet[0] = Address(incoming + 6);
        CreateBody(work.self, work.packet);
    }
}
void SmackablePhysicsObject::BuildExtraBodies(Construction& work) {
    auto* const attributes = reinterpret_cast<attrib::CollectionHandle*>(Part(work.self, 0xd0));
    auto* const cursor = reinterpret_cast<attrib::EntryCursor*>(
        const_cast<unsigned*>(work.frame->scaleOrCursor));
    unsigned index = 0;
    auto* found = attrib::HandleFindCursor(attributes, cursor, 0xda5f19f9u);
    CreditByte(work.frame->credit, 8);
    work.incoming[3] = found->Count();
    CreditByte(work.frame->credit, 7);
    attrib::CursorRelease(cursor);
    if (work.incoming[3] == 0) return;
    do {
        work.packet[5] = index;
        const void* entry = attributes->ValuePointer(0xda5f19f9u, static_cast<int>(index));
        if (entry == nullptr) {
            work.packet[5] = 16;
            entry = attrib::DefaultValuePtr(16);
        }
        const char* const name = Read<const char*>(entry, 0x0c);
        if (name != nullptr && Read<unsigned char>(name) != 0) {
            const unsigned key = Read<unsigned>(entry, 8);
            work.incoming[3] = key;
            work.incoming[6] = key;
            work.packet[2] = 0;
            work.packet[3] = 0;
            work.packet[4] = 0;
            work.incoming[5] = Address(work.packet + 2);
            work.packet[1] = Address(work.incoming + 3);
            work.packet[0] = Address(work.incoming + 6);
            CreateBody(work.self, work.packet);
        }
        ++index;
        found = attrib::HandleFindCursor(attributes, cursor, 0xda5f19f9u);
        CreditByte(work.frame->credit, 8);
        work.incoming[3] = found->Count();
        CreditByte(work.frame->credit, 7);
        attrib::CursorRelease(cursor);
    } while (index < work.incoming[3]);
}
void SmackablePhysicsObject::PublishBindings(Construction& work) {
    PhysicsObject::AttachNative(Part(work.self, 0x2c), Pointer(work.incoming[4]));
    const unsigned task = ::nfs::HashString(reinterpret_cast<const char*>(NFS_AT(physicsTaskName)));
    void* const reply = PublishTask(work.self, work.incoming + 3, task);
    Store(work.self, 0x10c, reply);
    attrib::PublishRatio_66a200(work.self);
    void* const layout = Read<void*>(work.self, 0xd8);
    const char* const listener = Read<const char*>(layout, 0x0c);
    if (listener != nullptr && Read<unsigned char>(listener) != 0) {
        void* const owner = Read<void*>(work.self, 0x34);
        CodeAt<Listen>(0x006fbe80u)(Part(work.self, 0xbc), owner,
            reinterpret_cast<const char*>(NFS_AT(smackableFactoryName)));
    }
}
void SmackablePhysicsObject::RunConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    InitializeBase(work.self, work.frame, work.incoming);
    InitializeMembers(work);
    InitializeStorage(work);
    BuildPrimaryBodies(work);
    BuildExtraBodies(work);
    PublishBindings(work);
    // Native normal return keeps credit7. RuntimeCleanup invokes its cleanup
    // normally as well, so this private guard suppresses only normal unwinding.
    work.completed = true;
}
void SmackablePhysicsObject::ReleaseConstructionCredit(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    if (work.retiring == 8) {
        attrib::CursorRelease(reinterpret_cast<attrib::EntryCursor*>(
            const_cast<unsigned*>(work.frame->scaleOrCursor)));
        return;
    }
    void* const self = work.frame->savedSelf;
    switch (work.retiring) {
    case 0: PhysicsObject::Destroy(self); break;
    case 1: CodeAt<MemberDestroy>(0x0067ea40u)(Part(self, 0xac)); break;
    case 2: CodeAt<MemberDestroy>(0x00667da0u)(Part(self, 0xb4)); break;
    case 3: array::UnregisterOwner(Part(self, 0xd0)); break;
    case 4: CodeAt<MemberDestroy>(0x00668100u)(Part(self, 0xc0)); break;
    case 5: CodeAt<MemberDestroy>(0x00668450u)(Part(self, 0xc8)); break;
    case 6: attrib::HandleRelease(reinterpret_cast<attrib::CollectionHandle*>(Part(self, 0xd0))); break;
    case 7: attrib::HandleRelease(reinterpret_cast<attrib::CollectionHandle*>(Part(self, 0x128))); break;
    }
}
void SmackablePhysicsObject::ReleaseConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    if (work.completed) return;
    const int credit = work.frame->credit;
    if (credit < 0) return;
    work.retiring = credit;
    work.frame->credit = credit - 1;
    // Each action retires its credit before entering. Protect the rest even
    // when that action throws, matching the native nine-state unwind map.
    platform::RunWithRuntimeCleanup(ReleaseConstructionCredit, ReleaseConstruction, payload);
}
SmackablePhysicsObject* SmackablePhysicsObject::ConstructIncoming(
        SmackablePhysicsObject* self, ConstructionFrame* frame,
        volatile unsigned* incoming, volatile unsigned* packet) {
    static_assert(sizeof(ConstructionFrame) == 0x70);
    static_assert(offsetof(ConstructionFrame, credit) == 0x6c);
    static_assert(offsetof(ConstructionFrame, scaleOrCursor) == 0x1c);
    static_assert(offsetof(ConstructionFrame, parameters) == 0x2c);
    Construction work{self, frame, incoming, packet, nullptr, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(RunConstruction, ReleaseConstruction, &work);
    return self;
}
SmackablePhysicsObject* SmackablePhysicsObject::Construct(void* storage,
        const void* placement, void* instance, void* record, unsigned fourth,
        void* source, unsigned simple, unsigned last) {
    ConstructionFrame frame;
    frame.credit = -1;
    volatile unsigned incoming[7] = {Address(placement), Address(instance), Address(record),
        fourth, Address(source), simple, last};
    volatile unsigned packet[6];
    return ConstructIncoming(static_cast<SmackablePhysicsObject*>(storage), &frame, incoming, packet);
}

void* SmackablePhysicsObject::BuildFactory(Factory& work) {
    auto& frame = *work.frame;
    message::SmackableParams_TypeName(const_cast<unsigned*>(&frame.gateOrName));
    const unsigned kind = work.incoming[1];
    unsigned base = 0;
    if (kind == 0xa6b47facu) {
        if (work.incoming[0] == frame.gateOrName) base = Address(work.incoming);
        else ::nfs::platform::BreakIntoDebugger();
    }
    asm volatile("" : "+r"(base) : : "memory");
    const void* const source = Read<const void*>(Pointer(base), 8);
    work.first = Read<unsigned char>(source, 0x50);
    work.gate = Read<unsigned char>(source, 0x58);
    work.owner = Read<void*>(source, 0x54);
    for (unsigned i = 0; i != 16; ++i) frame.request[i] = Read<unsigned>(source, 0x10 + 4*i);
    Store(frame.request, 0x40, work.first);
    Store(frame.request, 0x44, work.owner);
    Store(frame.request, 0x48, work.gate);
    if (work.owner == nullptr) return nullptr;

    void* table = Read<void*>(work.owner);
    const auto* const reference = static_cast<const attrib::CollectionHandle*>(
        Read<OwnerReply*>(table, 0x44)(work.owner));
    CodeAt<BindCopy>(0x00407cc0u)(&frame.primary, reference);
    void* const collection = Read<void*>(&frame.primary, 4);
    frame.credit = 0;
    if (collection == nullptr) return nullptr;
    // Found is BYTE-written, and its full word is passed to the product ctor.
    if (FindFactoryType(work.owner, &frame.found) != nullptr)
        Store(&frame.found, 0, static_cast<unsigned char>(1));
    const void* flag = frame.primary.ValuePointer(0xee0011e3u, 0);
    if (flag == nullptr) flag = attrib::DefaultValuePtr(1);
    if (Read<unsigned char>(flag) != 0 || work.gate != 0) {
        work.gate = 1;
        Store(&frame.gateOrName, 0, work.gate);
    } else {
        const unsigned char found = Read<unsigned char>(&frame.found);
        Store(&frame.gateOrName, 0, work.gate);
        if (found == 0 && Read<unsigned>(Pointer(::nfs::car::kSmackableInstanceCount.Address())) >= 20u
                && !AnyActive_684db0()) return nullptr;
    }
    table = Read<void*>(work.owner);
    Read<OwnerNotice*>(table, 0x0c)(work.owner);
    table = Read<void*>(work.owner);
    void* const picked = Read<OwnerReply*>(table, 0x40)(work.owner);
    frame.picked = picked;
    if (picked == nullptr) return nullptr;
    void* const attributes = Read<void*>(&frame.primary, 8);
    if (!HasUsableMass(attributes)) return nullptr;
    const bool gated = work.gate != 0;
    for (unsigned i = 0; i != 16; ++i) frame.matrix[i] = frame.request[i];
    void* const translation = const_cast<unsigned*>(frame.matrix + 12);
    const bool admitted = gated ? array::ShedUnderLimit(translation, 0)
        : sim::RigidBodyBudget::CanSpawn(static_cast<const float*>(translation), 0) != 0;
    if (!admitted) return nullptr;
    auto* const pool = reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool));
    if (Read<void*>(Pointer(NFS_AT(currentWorldUpdateActivity))) == nullptr) {
        auto* seed = static_cast<WorldUpdateActivity*>(
            pool->Allocate(sizeof(WorldUpdateActivity), nullptr));
        frame.allocation = seed;
        CreditByte(frame.credit, 1);
        if (seed != nullptr) seed = WorldUpdateActivity::Construct(seed, 0x3dcccccdu);
        CreditByte(frame.credit, 0);
        if (seed == nullptr) return nullptr;
    }
    void* const allocation = pool->Allocate(0x14c, nullptr);
    frame.allocation = allocation;
    CreditByte(frame.credit, 2);
    if (allocation == nullptr) return nullptr;
    SmackablePhysicsObject* const made = CallConstructor(allocation, &frame, work.owner);
    return made != nullptr ? Part(made, 0x2c) : nullptr;
}
void SmackablePhysicsObject::RunFactory(void* payload) {
    auto& work = *static_cast<Factory*>(payload);
    work.reply = BuildFactory(work);
    if (work.frame->credit >= 0) {
        work.frame->credit = -1;
        // Native normal paths release the primary but never the product room.
        attrib::HandleRelease(&work.frame->primary);
    }
}
void SmackablePhysicsObject::ReleaseFactoryCredit(void* payload) {
    auto& work = *static_cast<Factory*>(payload);
    if (work.retiring == 0) attrib::HandleRelease(&work.frame->primary);
    else memory::FastMem::ReleaseBlock(work.frame->allocation,
        work.retiring == 1 ? sizeof(WorldUpdateActivity) : 0x14cu);
}
void SmackablePhysicsObject::ReleaseFactory(void* payload) {
    auto& work = *static_cast<Factory*>(payload);
    const int credit = work.frame->credit;
    if (credit < 0) return;
    work.retiring = credit;
    work.frame->credit = credit == 0 ? -1 : 0;
    platform::RunWithRuntimeCleanup(ReleaseFactoryCredit, ReleaseFactory, payload);
}
void* SmackablePhysicsObject::CreateIncoming(FactoryFrame* frame, volatile unsigned* incoming) {
    static_assert(sizeof(FactoryFrame) == 0xcc);
    static_assert(offsetof(FactoryFrame, primary) == 8);
    static_assert(offsetof(FactoryFrame, allocation) == 0x1c);
    static_assert(offsetof(FactoryFrame, picked) == 0x20);
    static_assert(offsetof(FactoryFrame, request) == 0x34);
    static_assert(offsetof(FactoryFrame, matrix) == 0x80);
    static_assert(offsetof(FactoryFrame, credit) == 0xc8);
    Factory work{frame, incoming, nullptr, 0, 0, nullptr, -1};
    platform::RunWithRuntimeCleanup(RunFactory, ReleaseFactory, &work);
    return work.reply;
}
void* SmackablePhysicsObject::Create(unsigned typeName, unsigned kind, const void* parameters) {
    FactoryFrame frame;
    frame.credit = -1;
    volatile unsigned incoming[3] = {typeName, kind, Address(parameters)};
    return CreateIncoming(&frame, incoming);
}

SmackablePhysicsObject* NFS_THISCALL SmackablePhysicsObject::ConstructEntry(
        void*, const void*, void*, void*, unsigned, void*, unsigned, unsigned) {
    // Reserve the native frame and its six-word outgoing packet. The unused
    // four saved-register cells remain raw; this wrapper uses only an EBP CFA.
    asm volatile(
        "sub $152,%%esp\n\t.cfi_def_cfa_offset 156\n\tmovl $-1,148(%%esp)\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 160\n\t.cfi_offset 5,-160\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "lea 4(%%ebp),%%eax\n\tpush %%eax\n\tlea 160(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 44(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,156\n\t"
        "add $152,%%esp\n\t.cfi_def_cfa_offset 4\n\tret $28"
        : : [body] "i"(&SmackablePhysicsObject::ConstructIncoming) : "memory");
}
void* SmackablePhysicsObject::CreateEntry(unsigned, unsigned, const void*) {
    asm volatile(
        "sub $220,%%esp\n\t.cfi_def_cfa_offset 224\n\tmovl $-1,216(%%esp)\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 228\n\t.cfi_offset 5,-228\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea 228(%%ebp),%%eax\n\tpush %%eax\n\tlea 20(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,224\n\t"
        "add $220,%%esp\n\t.cfi_def_cfa_offset 4\n\tret"
        : : [body] "i"(&SmackablePhysicsObject::CreateIncoming) : "memory");
}
unsigned NFS_THISCALL SmackablePhysicsObject::CountSimulationTick(
        SmackablePhysicsObject*, unsigned) {
    // The base entry at 0x0068BA10 is a bare ret 4. The native method returns
    // the incoming word in EAX and INC leaves carry intact.
    asm volatile("movl 4(%%esp),%%eax\n\tincl %c[ticks](%%ecx)\n\tret $4"
        :: [ticks] "i"(offsetof(SmackablePhysicsObject, field_144)) : "memory");
}

void* NFS_THISCALL SmackableFieldD8FromInterface(const void* face) {
    auto* const object = reinterpret_cast<const SmackablePhysicsObject*>(
        static_cast<const char*>(face) - 0x88);
    return object->field_d8;
}


__attribute__((noipa)) void* NFS_THISCALL SmackableField104Entry(const void* face) {
    static_assert(offsetof(SmackablePhysicsObject, field_104) - offsetof(SmackablePhysicsObject, field_2c) == 0xd8);
    const auto* owner = reinterpret_cast<const SmackablePhysicsObject*>(
        static_cast<const unsigned char*>(face) - offsetof(SmackablePhysicsObject, field_2c));
    return owner->field_104;
}

__attribute__((noipa)) void* NFS_THISCALL SmackableField104EntryAlias(const void* face) {
    static_assert(offsetof(SmackablePhysicsObject, field_104) - offsetof(SmackablePhysicsObject, field_2c) == 0xd8);
    const auto* owner = reinterpret_cast<const SmackablePhysicsObject*>(
        static_cast<const unsigned char*>(face) - offsetof(SmackablePhysicsObject, field_2c));
    return owner->field_104;
}
} // namespace nfs::car
NFS_BIND_CODE(0x0066a340, nfs::car::SmackablePhysicsObject::CountSimulationTick);
NFS_DIAGNOSTIC_CODE(0x0066a340, nfs::car::SmackablePhysicsObject::CountSimulationTick);
NFS_BIND_CODE(0x00688660, nfs::car::SmackablePhysicsObject::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x00688660, nfs::car::SmackablePhysicsObject::ConstructEntry);
NFS_BIND_CODE(0x006895a0, nfs::car::SmackablePhysicsObject::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x006895a0, nfs::car::SmackablePhysicsObject::CreateEntry);

NFS_BIND_CODE(0x00687090, nfs::car::SmackableFieldD8FromInterface);
NFS_DIAGNOSTIC_CODE(0x00687090, nfs::car::SmackableFieldD8FromInterface);
NFS_BIND_CODE(0x006870a0, nfs::car::SmackableFieldD8FromInterface);
NFS_DIAGNOSTIC_CODE(0x006870a0, nfs::car::SmackableFieldD8FromInterface);

NFS_BIND_CODE(0x00686ff0, nfs::car::SmackableField104Entry);
NFS_DIAGNOSTIC_CODE(0x00686ff0, nfs::car::SmackableField104Entry);
NFS_BIND_CODE(0x00687000, nfs::car::SmackableField104EntryAlias);
NFS_DIAGNOSTIC_CODE(0x00687000, nfs::car::SmackableField104EntryAlias);
