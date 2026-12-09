#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/sim/interface_list_storage.h"
#include "game/memory/pools/fast_memory.h"
#include "game/car/physics/explosion_physics_object.h"
#include "game/math/transforms/identity_transform.h"
#include "game/math/vectors/vector_constants.h"
#include "platform/debug_break.h"
#include "game/car/physics/physicsobject.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::message {
unsigned* RBSimpleParams_TypeName(unsigned*);
unsigned* ExplosionParams_TypeName(unsigned*);
}
namespace nfs::car {
namespace {
typedef unsigned Word __attribute__((may_alias, aligned(1)));
template<class T> T Read(const void* owner, unsigned offset = 0) {
    typedef T Alias __attribute__((may_alias, aligned(1)));
    return *reinterpret_cast<const volatile Alias*>(
        static_cast<const unsigned char*>(owner) + offset);
}
template<class T> void Store(void* owner, unsigned offset, T value) {
    typedef T Alias __attribute__((may_alias, aligned(1)));
    *reinterpret_cast<volatile Alias*>(static_cast<unsigned char*>(owner) + offset) = value;
}
void* Part(void* owner, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(owner) + offset);
}
using BoundInitialize = void NFS_THISCALL(void*, void*);
using BoundDestroy = void NFS_THISCALL(void*);
using FindBody = void*(void*, void*, void*);

// FCOM retains ST0; arm only its low BYTE before FNSTSW, then narrow into S4.
__attribute__((noipa)) void ClampScale(const void* value, volatile int* credit,
                                      volatile unsigned* incoming) {
    asm volatile(
        "flds (%[value])\n\tfcoms " NFS_ASM_AT(earlySharedFloat0p01, +0x0, 0x00890dc4) "\n\t"
        "movb $1,(%[credit])\n\tfnstsw %%ax\n\ttestb $0x41,%%ah\n\tjnz 1f\n\t"
        "fstps (%[incoming])\n\tjmp 2f\n\t"
        "1: fstp %%st(0)\n\tmovl $0x3c23d70a,(%[incoming])\n\t2:"
        : : [value] "r"(value), [credit] "r"(credit), [incoming] "r"(incoming)
        : "eax", "cc", "st", "memory");
}

unsigned HashBodyName(volatile unsigned* lengthHome) {
    const unsigned text = NFS_AT(simpleRigidBodyFactoryName);
    *lengthHome = text;
    const unsigned hash = ::nfs::HashString(reinterpret_cast<const char*>(text));
    // Native5CC25D reuses the pending argument as the length of this fixed text.
    // The accepted ordinary hash API returns only the hash; retain its consumed
    // caller-side length word explicitly instead of relying on a port residue.
    *lengthHome = 15;
    return hash;
}

// The accepted684BB0 boundary receives two pointers and a raw four-word record.
__attribute__((naked, noipa)) void CreateBody(void*, const volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "mov 12(%%ebp),%%edx\n\tpush 20(%%edx)\n\tpush 16(%%edx)\n\tpush 12(%%edx)\n\t"
        "push 8(%%edx)\n\tpush 4(%%edx)\n\tpush (%%edx)\n\tmov 8(%%ebp),%%ecx\n\t"
        "call " NFS_ASM_CODE(6835120) "\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret\n\t" : : : "memory");
}
__attribute__((naked, noipa)) unsigned QueryMetadata(void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov (%%ecx),%%eax\n\tmov 20(%%eax),%%edx\n\tcall *%%edx\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : : "memory");
}
__attribute__((naked, noipa)) void QueryMetadataScale(void*, unsigned, volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "mov 8(%%ebp),%%ecx\n\tmov (%%ecx),%%edx\n\tmov 12(%%ebp),%%eax\n\tcall *24(%%edx)\n\t"
        "mov 16(%%ebp),%%edx\n\tfstps (%%edx)\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret" : : : "memory");
}

// Admission's two words are pending before the final three parameter stores.
__attribute__((naked, noipa)) unsigned char Admit(void*, unsigned, unsigned, unsigned) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "push $1\n\tpush 12(%%ebp)\n\tmov 8(%%ebp),%%edx\n\tmov 12(%%ebp),%%eax\n\t"
        "mov %%eax,16(%%edx)\n\tmov 16(%%ebp),%%eax\n\tmovb %%al,37(%%edx)\n\t"
        "mov 20(%%ebp),%%eax\n\tmov %%eax,40(%%edx)\n\t"
        "call " NFS_ASM_CODE(7263120) "\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret" : : : "memory");
}
// Three by-value source words are written; the fourth word remains unwritten.
__attribute__((naked, noipa)) ExplosionPhysicsObject* CallConstructor(
    void*, const volatile unsigned*) {
    asm volatile(
        "push %%ebp\n\t.cfi_def_cfa_offset 8\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "mov 12(%%ebp),%%edx\n\tsub $16,%%esp\n\tmov 4(%%edx),%%eax\n\tmov %%eax,(%%esp)\n\t"
        "mov 8(%%edx),%%eax\n\tmov %%eax,4(%%esp)\n\tmov 12(%%edx),%%eax\n\t"
        "mov %%eax,8(%%esp)\n\tpush (%%edx)\n\tmov 8(%%ebp),%%ecx\n\tcall %P[construct]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,4\n\tret"
        : : [construct] "i"(&ExplosionPhysicsObject::ConstructEntry) : "memory");
}
}

struct ExplosionPhysicsObject::ConstructionFrame {
    volatile unsigned typeKey;                 // E-64
    volatile unsigned scope;                   // E-60
    ExplosionPhysicsObject* volatile savedSelf; // E-56
    volatile unsigned typeName;                // E-52
    volatile unsigned tag;                     // E-48
    volatile unsigned typeNamePointer;         // E-44
    unsigned unk_18;
    volatile unsigned sourceOwner;             // E-36
    volatile unsigned first;                   // E-32
    volatile unsigned second;                  // E-28
    volatile unsigned third;                   // E-24
    volatile unsigned scaleBits;               // E-20
    volatile unsigned one;                     // E-16
    unsigned unk_34;
    unsigned unk_38;
    volatile int credit;                       // E-4
};
struct ExplosionPhysicsObject::Construction {
    ExplosionPhysicsObject* self;
    ConstructionFrame* frame;
    volatile unsigned* incoming;
    volatile unsigned* packet; // E-100..E-77; pending hash word is E-80
    volatile bool completed;
};
struct ExplosionPhysicsObject::FactoryFrame {
    volatile unsigned typeOrAllocation; // E-64
    volatile unsigned restoreStack;     // E-60
    unsigned parameters[11];            // E-56..E-13, +0C is never written
    unsigned unk_34;
    unsigned unk_38;
    volatile int credit;                // E-4
};
struct ExplosionPhysicsObject::Factory {
    FactoryFrame* frame;
    volatile unsigned* incoming;
    volatile unsigned* packet; // E-92..E-73, last word is never written
    void* reply;
    volatile bool completed;
};

void ExplosionPhysicsObject::PublishParameters(const void* parameters) {
    auto* const self = static_cast<volatile ExplosionPhysicsObject*>(this);
    self->primaryTable = NFS_AT(rdata_008AA638, 0x188);
    self->interfaceTable08 = NFS_AT(rdata_008AA638, 0x180);
    self->interfaceTable2c = NFS_AT(rdata_008AA638, 0xf0);
    self->interfaceTable38 = NFS_AT(rdata_008AA638, 0xd4);
    self->interfaceTable40 = NFS_AT(rdata_008AA638, 0xb8);
    self->unk_b4 = Read<unsigned>(parameters, 0x14);
    self->unk_b8 = Read<unsigned>(parameters, 0x18);
    self->bodyHandle = Read<void*>(parameters, 0x20);
    self->unk_c0 = 0;
    self->unk_c4 = Read<unsigned char>(parameters, 0x24);
    self->metadata = 0;
    self->metadataScaleBits = 0;
    self->unk_d0 = Read<unsigned char>(parameters, 0x25);
    self->unk_d4 = Read<unsigned>(parameters, 0x28);
}
void ExplosionPhysicsObject::BuildBody(Construction& work, const void* parameters) {
    auto& frame = *work.frame;
    const unsigned hash = HashBodyName(work.packet + 5);
    const unsigned owner = Read<unsigned>(parameters, 0x10);
    frame.typeKey = hash;
    const unsigned scope = Read<unsigned>(reinterpret_cast<void*>(NFS_AT(bss_0092C5E0)));
    work.packet[4] = reinterpret_cast<unsigned>(&frame.typeName);
    frame.scope = scope;
    message::RBSimpleParams_TypeName(const_cast<unsigned*>(&frame.typeName));
    const unsigned name = frame.typeName;
    frame.first = reinterpret_cast<unsigned>(::nfs::math::vectorConstants.zeroVector);
    frame.second = reinterpret_cast<unsigned>(::nfs::math::vectorConstants.zeroVector);
    const unsigned scale = work.incoming[0];
    frame.scaleBits = scale;
    frame.tag = 0xa6b47facu;
    frame.typeNamePointer = reinterpret_cast<unsigned>(&frame.typeName);
    frame.sourceOwner = owner;
    frame.third = reinterpret_cast<unsigned>(::nfs::math::IdentityTransform());
    frame.one = 0x3f800000u;
    work.packet[2] = name;
    work.packet[3] = frame.tag;
    const unsigned pointer = frame.typeNamePointer;
    work.incoming[0] = reinterpret_cast<unsigned>(work.packet + 2);
    work.packet[4] = pointer;
    work.packet[1] = reinterpret_cast<unsigned>(&frame.typeKey);
    work.packet[0] = reinterpret_cast<unsigned>(&frame.scope);
    CreateBody(this, work.packet);
}
void ExplosionPhysicsObject::CaptureBodyMetadata() {
    auto* const self = static_cast<volatile ExplosionPhysicsObject*>(this);
    void* const made = self->bodyHandle;
    if (made == nullptr) return;
    const unsigned count = Read<unsigned>(reinterpret_cast<void*>(NFS_AT(carModelIdRegistry, 0xc)));
    void* const first = Read<void*>(reinterpret_cast<void*>(NFS_AT(carModelIdRegistry, 4)));
    void* const found = CodeAt<FindBody>(0x005d51f0u)(
        first, Part(first, count * 8u), made);
    if (found == nullptr) return;
    void* const entry = Read<void*>(found, 4);
    if (entry == nullptr) return;
    const unsigned metadataReply = QueryMetadata(entry);
    self->metadata = metadataReply;
    QueryMetadataScale(entry, metadataReply, &self->metadataScaleBits);
}
void ExplosionPhysicsObject::RunConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    PhysicsObject::InitializeFromNames(work.self,
        reinterpret_cast<const char*>(NFS_AT(rdata_008AA7FC)),
        reinterpret_cast<const char*>(NFS_AT(rdata_008AA808)),
        reinterpret_cast<void*>(3u), nullptr, nullptr);
    work.frame->credit = 0;
    void* const base = work.self != nullptr ? Part(work.self, 0x10) : nullptr;
    CodeAt<BoundInitialize>(0x0067e930u)(Part(work.self, 0xac), base);
    static_cast<volatile ExplosionPhysicsObject*>(work.self)->memberTableAc = NFS_AT(rdata_008AA638, 0x19c);
    const void* const parameters = reinterpret_cast<const void*>(work.incoming[0]);
    work.self->PublishParameters(parameters);
    ClampScale(Part(const_cast<void*>(parameters), 0x1c), &work.frame->credit, work.incoming);
    work.self->BuildBody(work, parameters);
    work.self->CaptureBodyMetadata();
    work.completed = true;
}
void ExplosionPhysicsObject::ReleaseBase(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    if (work.completed || work.frame->credit != 0) return;
    work.frame->credit = -1;
    PhysicsObject::Destroy(work.frame->savedSelf);
}
void ExplosionPhysicsObject::ReleaseMember(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    CodeAt<BoundDestroy>(0x0067e900u)(Part(work.frame->savedSelf, 0xac));
}
void ExplosionPhysicsObject::ReleaseConstruction(void* payload) {
    auto& work = *static_cast<Construction*>(payload);
    if (work.completed) return;
    if (work.frame->credit == 1) {
        work.frame->credit = 0;
        platform::RunWithRuntimeCleanup(ReleaseMember, ReleaseBase, payload);
    } else ReleaseBase(payload);
}
ExplosionPhysicsObject* ExplosionPhysicsObject::ConstructIncoming(
        ExplosionPhysicsObject* self, ConstructionFrame* frame,
        volatile unsigned* incoming, volatile unsigned* packet) {
    static_assert(sizeof(ConstructionFrame) == 64);
    static_assert(offsetof(ConstructionFrame, savedSelf) == 8);
    static_assert(offsetof(ConstructionFrame, credit) == 60);
    frame->savedSelf = self;
    Construction work{self, frame, incoming, packet, false};
    platform::RunWithRuntimeCleanup(RunConstruction, ReleaseConstruction, &work);
    return self;
}
ExplosionPhysicsObject* ExplosionPhysicsObject::Construct(void* storage, const void* parameters) {
    ConstructionFrame frame;
    frame.credit = -1;
    volatile unsigned incoming[5];
    incoming[0] = reinterpret_cast<unsigned>(parameters);
    volatile unsigned packet[6];
    return ConstructIncoming(static_cast<ExplosionPhysicsObject*>(storage), &frame, incoming, packet);
}

void* ExplosionPhysicsObject::BuildFactory(Factory& work) {
    auto& frame = *work.frame;
    message::ExplosionParams_TypeName(const_cast<unsigned*>(&frame.typeOrAllocation));
    const unsigned kind = work.incoming[1];
    const unsigned name = work.incoming[0];
    unsigned base = 0;
    if (kind == 0xa6b47facu) {
        if (name == frame.typeOrAllocation) base = reinterpret_cast<unsigned>(work.incoming);
        else ::nfs::platform::BreakIntoDebugger();
    }
    asm volatile("" : "+r"(base) : : "memory");
    const void* const source = Read<void*>(reinterpret_cast<void*>(base), 8);
    unsigned second = Read<unsigned>(source, 4);
    unsigned first = Read<unsigned>(source);
    Store(frame.parameters, 4, second);
    second = Read<unsigned>(source, 0x14); Store(frame.parameters, 0x14, second);
    second = Read<unsigned>(source, 0x18); Store(frame.parameters, 0x18, second);
    second = Read<unsigned>(source, 0x1c); Store(frame.parameters, 0x1c, second);
    second = Read<unsigned>(source, 0x20);
    Store(frame.parameters, 0, first);
    first = Read<unsigned>(source, 8);
    Store(frame.parameters, 0x20, second);
    unsigned char byte = Read<unsigned char>(source, 0x24);
    Store(frame.parameters, 8, first);
    first = Read<unsigned>(source, 0x10);
    Store(frame.parameters, 0x24, byte);
    byte = Read<unsigned char>(source, 0x25);
    const unsigned last = Read<unsigned>(source, 0x28);
    if (Admit(frame.parameters, first, byte, last) == 0) return nullptr;
    void* const allocation = reinterpret_cast<memory::FastMem*>(NFS_AT(fastMemoryPool))->Allocate(0xd8, nullptr);
    frame.typeOrAllocation = reinterpret_cast<unsigned>(allocation);
    frame.credit = 0;
    if (allocation == nullptr) return nullptr;
    const unsigned sourceWord = work.incoming[2];
    work.packet[1] = name;
    work.packet[2] = kind;
    work.packet[3] = sourceWord;
    frame.restoreStack = reinterpret_cast<unsigned>(work.packet + 1);
    work.packet[0] = reinterpret_cast<unsigned>(frame.parameters);
    ExplosionPhysicsObject* const made = CallConstructor(allocation, work.packet);
    return made != nullptr ? Part(made, 0x2c) : nullptr;
}
void ExplosionPhysicsObject::RunFactory(void* payload) {
    auto& work = *static_cast<Factory*>(payload);
    work.reply = BuildFactory(work);
    work.completed = true;
}
void ExplosionPhysicsObject::ReleaseFactory(void* payload) {
    auto& work = *static_cast<Factory*>(payload);
    if (work.completed || work.frame->credit != 0) return;
    work.frame->credit = -1;
    memory::FastMem::ReleaseBlock(reinterpret_cast<void*>(work.frame->typeOrAllocation), 0xd8);
}
void* ExplosionPhysicsObject::CreateIncoming(FactoryFrame* frame, volatile unsigned* incoming,
                                           volatile unsigned* packet) {
    static_assert(sizeof(FactoryFrame) == 64);
    static_assert(offsetof(FactoryFrame, parameters) == 8);
    static_assert(offsetof(FactoryFrame, credit) == 60);
    Factory work{frame, incoming, packet, nullptr, false};
    platform::RunWithRuntimeCleanup(RunFactory, ReleaseFactory, &work);
    return work.reply;
}
void* ExplosionPhysicsObject::Create(const ExplosionSource& source) {
    FactoryFrame frame;
    frame.credit = -1;
    volatile unsigned incoming[3] = {source.typeName, source.kind, reinterpret_cast<unsigned>(source.parameters)};
    volatile unsigned packet[5];
    return CreateIncoming(&frame, incoming, packet);
}

ExplosionPhysicsObject* NFS_THISCALL ExplosionPhysicsObject::ConstructEntry(
        void*, const void*, unsigned, unsigned, unsigned, unsigned) {
    asm volatile(
        "sub $64,%%esp\n\t.cfi_def_cfa_offset 68\n\tmovl $-1,60(%%esp)\n\t"
        "push %%ebx\n\t.cfi_def_cfa_offset 72\n\t.cfi_offset 3,-72\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 76\n\t.cfi_offset 6,-76\n\t"
        "push %%edi\n\t.cfi_def_cfa_offset 80\n\t.cfi_offset 7,-80\n\t"
        "sub $24,%%esp\n\t.cfi_def_cfa_offset 104\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 108\n\t.cfi_offset 5,-108\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\t"
        "lea 4(%%ebp),%%eax\n\tpush %%eax\n\tlea 108(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 40(%%ebp),%%eax\n\tpush %%eax\n\tpush %%ecx\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,104\n\t"
        "add $24,%%esp\n\t.cfi_def_cfa_offset 80\n\tpop %%edi\n\t.cfi_restore 7\n\t"
        ".cfi_def_cfa_offset 76\n\tpop %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 72\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\t.cfi_def_cfa_offset 68\n\t"
        "add $64,%%esp\n\t.cfi_def_cfa_offset 4\n\tret $20"
        : : [body] "i"(&ExplosionPhysicsObject::ConstructIncoming) : "memory");
}
void* ExplosionPhysicsObject::CreateEntry(unsigned, unsigned, const void*) {
    asm volatile(
        "sub $64,%%esp\n\t.cfi_def_cfa_offset 68\n\tmovl $-1,60(%%esp)\n\t"
        "push %%esi\n\t.cfi_def_cfa_offset 72\n\t.cfi_offset 6,-72\n\t"
        "push %%edi\n\t.cfi_def_cfa_offset 76\n\t.cfi_offset 7,-76\n\t"
        "sub $20,%%esp\n\t.cfi_def_cfa_offset 96\n\t"
        "push %%ebp\n\t.cfi_def_cfa_offset 100\n\t.cfi_offset 5,-100\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tand $-16,%%esp\n\tsub $4,%%esp\n\t"
        "lea 4(%%ebp),%%eax\n\tpush %%eax\n\tlea 100(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 32(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[body]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_restore 5\n\t.cfi_def_cfa 4,96\n\t"
        "add $20,%%esp\n\t.cfi_def_cfa_offset 76\n\tpop %%edi\n\t.cfi_restore 7\n\t"
        ".cfi_def_cfa_offset 72\n\tpop %%esi\n\t.cfi_restore 6\n\t.cfi_def_cfa_offset 68\n\t"
        "add $64,%%esp\n\t.cfi_def_cfa_offset 4\n\tret"
        : : [body] "i"(&ExplosionPhysicsObject::CreateIncoming) : "memory");
}
long double NFS_THISCALL ExplosionPhysicsObject::MeasureBodyFromMember(void* face) {
    using Find = void* NFS_THISCALL(void*);
    using Measure = long double NFS_THISCALL(void*);
    // The +0xac table first asks the +0x2c interface for a body.
    auto* const owner = reinterpret_cast<ExplosionPhysicsObject*>(
        static_cast<unsigned char*>(face) - offsetof(ExplosionPhysicsObject, memberTableAc));
    void* const baseFace = &owner->interfaceTable2c;
    void* const body = Read<Find*>(reinterpret_cast<const void*>(owner->interfaceTable2c), 0x50)(baseFace);
    if (body != nullptr) {
        return Read<Measure*>(Read<void*>(body), 0x14)(body);
    }
    return Read<float>(reinterpret_cast<const void*>(NFS_AT(sharedFloatZero)));
}

struct ExplosionBodyMember;
struct PhysicsObjectInterface2c;

// These member slots interpret the same four bytes as the native FLD, even
// when the owner also uses the storage as an integer word.
template <std::size_t FieldOffset>
__attribute__((naked, noipa))
float NFS_THISCALL ReadExplosionMemberFloat(const ExplosionBodyMember*) {
    constexpr auto offset = FieldOffset - offsetof(ExplosionPhysicsObject, memberTableAc);
    asm volatile("flds %c0(%%ecx)\n\tret" : : "i"(offset));
}

__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadExplosionMemberByteD0(const ExplosionBodyMember*) {
    constexpr auto offset = offsetof(ExplosionPhysicsObject, unk_d0) - offsetof(ExplosionPhysicsObject, memberTableAc);
    asm volatile("movb %c0(%%ecx),%%al\n\tret" : : "i"(offset) : "eax");
}

__attribute__((naked, noipa))
float NFS_THISCALL ReadExplosionMetadataScale(const PhysicsObjectInterface2c*) {
    constexpr auto offset = offsetof(ExplosionPhysicsObject, metadataScaleBits) - offsetof(ExplosionPhysicsObject, interfaceTable2c);
    asm volatile("flds %c0(%%ecx)\n\tret" : : "i"(offset));
}

unsigned NFS_THISCALL ExplosionWord9cFromInterface(const void* face) {
    return *reinterpret_cast<const unsigned*>(static_cast<const char*>(face) - 0x80 + 0x9c);
}

__attribute__((naked, noipa))
float NFS_THISCALL ExplosionMetadataScaleFromMember(const ExplosionBodyMember*) {
    constexpr auto adjust = offsetof(ExplosionPhysicsObject, memberTableAc) -
                            offsetof(ExplosionPhysicsObject, interfaceTable2c);
    static_assert(adjust == 0x80);
    asm volatile("sub $%c[adjust],%%ecx\n\tjmp %P[target]"
        : : [adjust] "i"(adjust), [target] "i"(&ReadExplosionMetadataScale) : "ecx", "cc");
}


void* NFS_THISCALL ExplosionBodyHandleEntry(const void* face) {
    static_assert(offsetof(ExplosionPhysicsObject, bodyHandle) - offsetof(ExplosionPhysicsObject, memberTableAc) == 0x10);
    const auto* owner = reinterpret_cast<const ExplosionPhysicsObject*>(
        static_cast<const unsigned char*>(face) - offsetof(ExplosionPhysicsObject, memberTableAc));
    return owner->bodyHandle;
}

unsigned NFS_THISCALL ExplosionFieldD4Entry(const void* face) {
    static_assert(offsetof(ExplosionPhysicsObject, unk_d4) - offsetof(ExplosionPhysicsObject, memberTableAc) == 0x28);
    const auto* owner = reinterpret_cast<const ExplosionPhysicsObject*>(
        static_cast<const unsigned char*>(face) - offsetof(ExplosionPhysicsObject, memberTableAc));
    return owner->unk_d4;
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL ExplosionDefaultSlot31(
    const PhysicsObjectInterface2c*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) unsigned NFS_THISCALL ExplosionDefaultSlot32(
    const PhysicsObjectInterface2c*) {
    asm volatile("xorl %%eax, %%eax\n\tret" ::: "eax", "cc");
}

unsigned NFS_THISCALL SetExplosionMetadata(unsigned* face, unsigned metadata,
                                          unsigned scaleBits) {
    constexpr auto faceOffset = offsetof(ExplosionPhysicsObject, interfaceTable2c);
    static_assert(offsetof(ExplosionPhysicsObject, metadata) - faceOffset == 0x9c);
    static_assert(offsetof(ExplosionPhysicsObject, metadataScaleBits) - faceOffset == 0xa0);
    auto& object = *reinterpret_cast<ExplosionPhysicsObject*>(
        reinterpret_cast<unsigned char*>(face) - faceOffset);
    asm volatile("" : "+r"(metadata), "+r"(scaleBits) : : "memory");
    static_cast<volatile unsigned&>(object.metadata) = metadata;
    static_cast<volatile unsigned&>(object.metadataScaleBits) = scaleBits;
    return metadata;
}

unsigned NFS_THISCALL ExplosionMetadataEntry(const void* face) {
    static_assert(offsetof(ExplosionPhysicsObject, metadata) - offsetof(ExplosionPhysicsObject, interfaceTable2c) == 0x9c);
    const auto* owner = reinterpret_cast<const ExplosionPhysicsObject*>(
        static_cast<const unsigned char*>(face) - offsetof(ExplosionPhysicsObject, interfaceTable2c));
    return owner->metadata;
}
} // namespace nfs::car
NFS_BIND_CODE(0x00668a30, nfs::car::ExplosionPhysicsObject::MeasureBodyFromMember);
NFS_DIAGNOSTIC_CODE(0x00668a30, nfs::car::ExplosionPhysicsObject::MeasureBodyFromMember);
NFS_BIND_CODE(0x006872d0, nfs::car::ExplosionPhysicsObject::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x006872d0, nfs::car::ExplosionPhysicsObject::ConstructEntry);
NFS_BIND_CODE(0x00688ed0, nfs::car::ExplosionPhysicsObject::CreateEntry);
NFS_DIAGNOSTIC_CODE(0x00688ed0, nfs::car::ExplosionPhysicsObject::CreateEntry);

NFS_BIND_CODE(0x006875d0, nfs::car::ExplosionWord9cFromInterface);
NFS_DIAGNOSTIC_CODE(0x006875d0, nfs::car::ExplosionWord9cFromInterface);
NFS_BIND_CODE(0x006875e0, nfs::car::ExplosionMetadataScaleFromMember);
NFS_DIAGNOSTIC_CODE(0x006875e0, nfs::car::ExplosionMetadataScaleFromMember);

NFS_BIND_CODE(0x006874b0, nfs::car::ExplosionBodyHandleEntry);
NFS_DIAGNOSTIC_CODE(0x006874b0, nfs::car::ExplosionBodyHandleEntry);
NFS_BIND_CODE(0x00687510, nfs::car::ExplosionFieldD4Entry);
NFS_DIAGNOSTIC_CODE(0x00687510, nfs::car::ExplosionFieldD4Entry);
NFS_BIND_CODE(0x00687520, nfs::car::SetExplosionMetadata);
NFS_DIAGNOSTIC_CODE(0x00687520, nfs::car::SetExplosionMetadata);
NFS_BIND_CODE(0x00687540, nfs::car::ExplosionMetadataEntry);
NFS_DIAGNOSTIC_CODE(0x00687540, nfs::car::ExplosionMetadataEntry);

NFS_BIND_CODE(0x00687570, nfs::car::ExplosionDefaultSlot31);
NFS_DIAGNOSTIC_CODE(0x00687570, nfs::car::ExplosionDefaultSlot31);

NFS_BIND_CODE(0x00687560, nfs::car::ExplosionDefaultSlot32);
NFS_DIAGNOSTIC_CODE(0x00687560, nfs::car::ExplosionDefaultSlot32);

NFS_BIND_CODE(0x006874c0, nfs::car::ReadExplosionMemberFloat<offsetof(nfs::car::ExplosionPhysicsObject, unk_b4)>);
NFS_DIAGNOSTIC_CODE(0x006874c0, nfs::car::ReadExplosionMemberFloat<offsetof(nfs::car::ExplosionPhysicsObject, unk_b4)>);

NFS_BIND_CODE(0x006874d0, nfs::car::ReadExplosionMemberFloat<offsetof(nfs::car::ExplosionPhysicsObject, unk_b8)>);
NFS_DIAGNOSTIC_CODE(0x006874d0, nfs::car::ReadExplosionMemberFloat<offsetof(nfs::car::ExplosionPhysicsObject, unk_b8)>);

NFS_BIND_CODE(0x00687550, nfs::car::ReadExplosionMetadataScale);
NFS_DIAGNOSTIC_CODE(0x00687550, nfs::car::ReadExplosionMetadataScale);

NFS_BIND_CODE(0x00687500, nfs::car::ReadExplosionMemberByteD0);
NFS_DIAGNOSTIC_CODE(0x00687500, nfs::car::ReadExplosionMemberByteD0);
