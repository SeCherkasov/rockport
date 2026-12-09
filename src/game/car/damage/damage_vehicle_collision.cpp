#if defined(__x86_64__)
#include "game/car/damage/damagevehicle.h"
namespace nfs::car {
bool DamageVehicle::OnCollision(const WorldCollisionEvent& event) { return ApplyVehicleCollision(*this, event); }
bool DamageRacer::OnCollision(const WorldCollisionEvent& event) { return ApplyVehicleCollision(*this, event); }
}
#else
#include "core/original_data/shared/mid_rdata_numeric_operands.h"
#include "game/car/damage/damagevehicle.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/math/legacy/rawmath.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
long double LengthOf_410180(const float*);
}

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
using Notify = void NFS_THISCALL(void*, unsigned);
using Record = void*(unsigned);
using ApplyDamage = void NFS_THISCALL(void*, void*, const float*, float, float,
                                      attrib::CollectionHandle*, void*);

template <class T> T Read(const void* base, unsigned offset) {
    return *reinterpret_cast<const volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
void* Offset(void* base, unsigned offset) {
    return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + offset);
}
template <class Fn> Fn* Slot(unsigned table, unsigned offset) {
    return reinterpret_cast<Fn*>(Read<Word>(reinterpret_cast<void*>(table), offset));
}
// Preserve the status seed and the native table-in-EDX callback packet.
unsigned ReadCollisionView(void*, unsigned) __attribute__((naked, noipa));
unsigned ReadCollisionView(void*, unsigned) {
    asm volatile("mov 4(%%esp),%%ecx\n\tmov 8(%%esp),%%eax\n\t"
                 "mov (%%ecx),%%edx\n\tcall *0x54(%%edx)\n\tret"
                 : : : "memory");
}
// Publish the pending key before arming the matching surface cleanup.
unsigned RecordLookupArmed(Record*, unsigned, volatile int*, int)
    __attribute__((naked, noipa));
unsigned RecordLookupArmed(Record*, unsigned, volatile int*, int) {
    asm volatile("mov 8(%%esp),%%eax\n\tmov 12(%%esp),%%ecx\n\t"
                 "mov 16(%%esp),%%edx\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov %%edx,(%%ecx)\n\tcall *8(%%esp)\n\t"
                 "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
                 : : : "memory", "cc");
}
}  // namespace

// Native E is the incoming ESP. The entry retains all exposed local homes.
struct DamageVehicle::CollisionFrame {
    unsigned savedRegisters[3];
    volatile float scale;                         // E-84
    volatile float speed;                         // E-80
    volatile unsigned frontNormal[3];             // E-76
    volatile unsigned backNormal[3];              // E-64
    attrib::CollectionHandle frontSurface;        // E-52
    attrib::CollectionHandle backSurface;         // E-32
    unsigned nativeRegistration[2];
    volatile int state;                           // E-4
};

struct DamageVehicle::Collision {
    DamageVehicle* const vehicle;
    CollisionFrame& frame;
    volatile unsigned& damageHome;
    void* const event;
    unsigned reply;

    unsigned __attribute__((noipa, optimize("no-omit-frame-pointer"))) ProbeSpeed() {
        struct Packet { void* event; volatile unsigned* home; volatile float* speed;
                        const volatile float* limit; };
        Packet packet{event, &damageHome, &frame.speed,
            reinterpret_cast<const volatile float*>(NFS_AT(sharedUnitAndBaseInterface))};
        unsigned result;
        // z,y,x loads; wide x*x+y*y+z*z, one DWORD rounding into actual S4.
        // The root's complete EAX then receives the native FNSTSW AX update.
        asm volatile("mov 0(%[p]),%%ecx\n\tmov 4(%[p]),%%edx\n\t"
            "flds 0x28(%%ecx)\n\tflds 0x24(%%ecx)\n\tflds 0x20(%%ecx)\n\t"
            "fld %%st(0)\n\tfmul %%st(1),%%st\n\tfld %%st(2)\n\t"
            "fmul %%st(3),%%st\n\tfaddp %%st,%%st(1)\n\tfld %%st(3)\n\t"
            "fmul %%st(4),%%st\n\tfaddp %%st,%%st(1)\n\tfstps (%%edx)\n\t"
            "mov (%%edx),%%eax\n\tfstp %%st(0)\n\tpush %%eax\n\t"
            "fstp %%st(0)\n\tfstp %%st(0)\n\tcall %P[root]\n\tadd $4,%%esp\n\t"
            "mov 8(%[p]),%%edx\n\tfsts (%%edx)\n\t"
            "mov 12(%[p]),%%edx\n\tfcomps (%%edx)\n\tfnstsw %%ax"
            : "=&a"(result) : [p] "S"(&packet), [root] "i"(&math::SquareRootRaw)
            : "ecx", "edx", "st", "st(1)", "st(2)", "st(3)", "st(4)", "memory", "cc");
        return result;
    }

    unsigned ScaleDamage(void* source) {
        struct Packet { void* source; void* event; volatile float* scale;
                        volatile unsigned* damage; };
        Packet packet{source, event, &frame.scale, &damageHome};
        unsigned kind;
        // Keep the wide virtual reply while storing its rounded scale copy.
        // The event kind DWORD is read before the force multiply and S4 store.
        asm volatile("mov 0(%[p]),%%eax\n\tmov %%eax,%%ecx\n\tmov (%%ecx),%%edx\n\t"
            "call *0x18(%%edx)\n\tmov 8(%[p]),%%edx\n\tfsts (%%edx)\n\t"
            "mov 4(%[p]),%%ecx\n\tmov 0x1c(%%ecx),%%eax\n\tfmuls 0x5c(%%ecx)\n\t"
            "mov 12(%[p]),%%edx\n\tfstps (%%edx)"
            : "=&a"(kind) : [p] "S"(&packet) : "ecx", "edx", "st", "memory", "cc");
        return kind;
    }

    void DoubleCollisionDamage() {
        const unsigned value = Read<Word>(event, 0x2c);
        const unsigned table = vehicle->damageListenerTable;
        Slot<Notify>(table, 8)(Offset(vehicle, 0x4c), value);
        void* const owner = static_cast<void*>(vehicle->behaviorOwner);
        unsigned mine = Read<Word>(owner, 8);
        // Materialize the native key read before the following event-word read.
        asm volatile("" : "+r"(mine) : : "memory");
        const unsigned other = Read<Word>(event, 0x4c);
        if (other == mine) {
            asm volatile("flds %[scale]\n\tfmuls %[force]\n\tfadd %%st(0),%%st\n\tfstps %[damage]"
                : [damage] "=m"(damageHome)
                : [scale] "m"(frame.scale), [force] "m"(*reinterpret_cast<const volatile float*>(Offset(event, 0x6c)))
                : "st", "memory");
        } else {
            asm volatile("flds %[damage]\n\tfadd %%st(0),%%st\n\tfstps %[damage]"
                : [damage] "+m"(damageHome) : : "st", "memory");
        }
    }

    void CaptureFrontContact() {
        const unsigned x = Read<Word>(event, 0x10);
        const unsigned y = Read<Word>(event, 0x14);
        const unsigned z = Read<Word>(event, 0x18);
        frame.frontNormal[2] = z;
        frame.frontNormal[1] = y;
        frame.frontNormal[0] = x;
        vehicle->collisionPointXBits = Read<Word>(event, 0x50);
        vehicle->collisionPointYBits = Read<Word>(event, 0x54);
        vehicle->collisionPointZBits = Read<Word>(event, 0x58);
    }

    void CaptureBackContact() {
        struct Packet { void* event; DamageVehicle* vehicle;
                        volatile unsigned* normal; const volatile float* minus; };
        Packet packet{event, vehicle, frame.backNormal,
            reinterpret_cast<const volatile float*>(NFS_AT(sharedVehicleAndMathNegativeOne))};
        // Native interleaves the rounded normal and raw contact writes.
        asm volatile("mov 0(%[p]),%%ecx\n\tmov 8(%[p]),%%edx\n\t"
            "flds 0x10(%%ecx)\n\tmov 12(%[p]),%%eax\n\tfmuls (%%eax)\n\t"
            "mov 0x60(%%ecx),%%ebx\n\tfstps (%%edx)\n\t"
            "flds 0x14(%%ecx)\n\tfmuls (%%eax)\n\tfstps 4(%%edx)\n\t"
            "flds 0x18(%%ecx)\n\tmov 4(%[p]),%%edi\n\t"
            "mov %%ebx,%c[x](%%edi)\n\tmov 0x64(%%ecx),%%ebx\n\tfmuls (%%eax)\n\t"
            "mov %%ebx,%c[y](%%edi)\n\tmov 0x68(%%ecx),%%ecx\n\tfstps 8(%%edx)\n\t"
            "mov %%ecx,%c[z](%%edi)"
            : : [p] "S"(&packet), [x] "i"(offsetof(DamageVehicle, collisionPointXBits)),
                [y] "i"(offsetof(DamageVehicle, collisionPointYBits)),
                [z] "i"(offsetof(DamageVehicle, collisionPointZBits))
            : "eax", "ebx", "ecx", "edx", "edi", "st", "memory");
    }

    void DispatchContact(bool front) {
        const unsigned pointOffset = front ? 0x50u : 0x60u;
        math::LengthOf_410180(static_cast<const float*>(Offset(event, pointOffset)));
        const unsigned surfaceOffset = front ? 0x0cu : 0x7cu;
        attrib::Collection* const source = Read<attrib::Collection*>(event, surfaceOffset);
        attrib::CollectionHandle* const surface = front ? &frame.frontSurface : &frame.backSurface;
        attrib::CollectionHandle::BindSurfaceOrFallback(surface, source);
        const unsigned key = Read<Word>(event, front ? 0x4cu : 0x3cu);
        const unsigned table = vehicle->primaryTable;  // held across record lookup
        void* const record = reinterpret_cast<void*>(RecordLookupArmed(
            CodeAt<Record>(0x0041ad40u), key, &frame.state, front ? 0 : 1));
        const unsigned speed = *reinterpret_cast<const volatile Word*>(&frame.speed);
        const unsigned damage = damageHome;           // actual S4, late after lookup
        const float* const normal = reinterpret_cast<const float*>(
            const_cast<unsigned*>(front ? frame.frontNormal : frame.backNormal));
        void* const contact = Offset(event, front ? 0x30u : 0x40u);
        Slot<ApplyDamage>(table, 0x28)(vehicle, contact, normal,
            __builtin_bit_cast(float, damage), __builtin_bit_cast(float, speed), surface, record);
        frame.state = -1;                             // 6A879A, before release
        reply = attrib::HandleReleaseWithReply(surface);
    }

    static void Run(void* payload) {
        auto& work = *static_cast<Collision*>(payload);
        const unsigned status = work.ProbeSpeed();
        work.reply = status;
        // JNP after TEST AH,5 skips ordered below; unordered (AH&5==5) continues.
        if ((((status >> 8) ^ (status >> 10)) & 1u) != 0) return;
        void* const behavior = static_cast<void*>(work.vehicle->behaviorOwner);
        void* const source = reinterpret_cast<void*>(ReadCollisionView(behavior, status));
        if ((work.ScaleDamage(source) & 7u) == 1u) work.DoubleCollisionDamage();
        void* const heldOwner = static_cast<void*>(work.vehicle->behaviorOwner);
        unsigned first = Read<Word>(heldOwner, 8);
        // Materialize the native key read before the following event-word read.
        asm volatile("" : "+r"(first) : : "memory");
        if (Read<Word>(work.event, 0x3c) == first) {
            work.CaptureFrontContact();
            work.DispatchContact(true);
        } else {
            const unsigned second = Read<Word>(heldOwner, 8);  // native 6A86FB reread
            work.reply = second;
            if (Read<Word>(work.event, 0x4c) != second) return;
            work.CaptureBackContact();
            work.DispatchContact(false);
        }
    }

    static void Release(void* payload) {
        auto& work = *static_cast<Collision*>(payload);
        const int state = work.frame.state;
        if (state < 0) return;
        work.frame.state = -1;                        // both unwind predecessors are -1
        attrib::HandleRelease(state == 0 ? &work.frame.frontSurface : &work.frame.backSurface);
    }
};

unsigned DamageVehicle::OnCollisionIncoming(DamageVehicle* vehicle, CollisionFrame* frame,
                                             volatile unsigned* originalHome) {
    static_assert(sizeof(CollisionFrame) == 0x60);
    static_assert(offsetof(CollisionFrame, scale) == 0x0c);
    static_assert(offsetof(CollisionFrame, speed) == 0x10);
    static_assert(offsetof(CollisionFrame, frontNormal) == 0x14);
    static_assert(offsetof(CollisionFrame, backNormal) == 0x20);
    static_assert(offsetof(CollisionFrame, frontSurface) == 0x2c);
    static_assert(offsetof(CollisionFrame, backSurface) == 0x40);
    static_assert(offsetof(CollisionFrame, state) == 0x5c);
    frame->state = -1;
    Collision work{Opaque(vehicle), *frame, *originalHome,
                   reinterpret_cast<void*>(*originalHome), 0u};
    platform::RunWithRuntimeCleanup(Collision::Run, Collision::Release, &work);
    return work.reply;
}

unsigned DamageVehicle::OnCollision(void* event) {
    CollisionFrame frame;
    volatile unsigned originalHome = reinterpret_cast<unsigned>(event);
    return OnCollisionIncoming(this, &frame, &originalHome);
}

unsigned NFS_THISCALL DamageVehicle::OnCollisionEntry(void*, void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tsub $0x60,%%esp\n\t.cfi_adjust_cfa_offset 96\n\t"
        "mov %%esp,%%edx\n\tsub $0x54,%%ecx\n\t"
        "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $0x6c,%%esp\n\t.cfi_adjust_cfa_offset -108\n\tret $4"
        : : [body] "i"(&OnCollisionIncoming) : "memory", "cc");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006a85b0, nfs::car::DamageVehicle::OnCollisionEntry);
NFS_DIAGNOSTIC_CODE(0x006a85b0, nfs::car::DamageVehicle::OnCollisionEntry);
#endif
