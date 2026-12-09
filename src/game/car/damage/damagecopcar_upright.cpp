#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/cinematic_storage.h"
#include "game/car/damage/damagecopcar.h"

#include "core/hook.h"
#include "core/opaque.h"
#include "game/sim/registered_interface.h"
#include "game/sim/object_index_lifetime.h"
#include "core/original_data/shared/objects.h"

namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void*, unsigned);
}

namespace nfs::car {
namespace {
using Word = unsigned __attribute__((may_alias));
struct __attribute__((may_alias)) UprightVector {
    float x;
    float y;
    float z;
};
static_assert(sizeof(UprightVector) == 12);
unsigned Address(const void* pointer) { return reinterpret_cast<unsigned>(pointer); }
unsigned Read(unsigned address) { return *reinterpret_cast<const volatile Word*>(address); }
unsigned char ReadByte(unsigned address) {
    return *reinterpret_cast<const volatile unsigned char*>(address);
}
void Write(unsigned address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}

// Observe the complete callback reply, even when its consumer tests only AL.
// Each lookup reads the live table anew; a previous callback may replace it.
unsigned Invoke(void* object, unsigned slot) {
    using Callback = unsigned NFS_THISCALL(void*);
    const unsigned table = Read(Address(object));
    return reinterpret_cast<Callback*>(Read(table + slot))(object);
}

// Native z product, y product, sum, x product, sum. Extended intermediates
// stay in x87 registers until FCOMP; no F32/F64 spill or C++ comparison.
// FNSTSW replaces AX only: the callback's high EAX word remains observable.
unsigned DotStatus(unsigned reply, const volatile UprightVector& up,
                   const volatile UprightVector& axis) {
    const auto& half = *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
    asm volatile("flds %[az]\n\tfmuls %[uz]\n\tflds %[ay]\n\tfmuls %[uy]\n\t"
                 "faddp\n\tflds %[ux]\n\tfmuls %[ax]\n\tfaddp\n\t"
                 "fcomps %[half]\n\tfnstsw %%ax"
        : "+a"(reply)
        : [az] "m"(axis.z), [uz] "m"(up.z), [ay] "m"(axis.y),
          [uy] "m"(up.y), [ux] "m"(up.x), [ax] "m"(axis.x),
          [half] "m"(half)
        : "st", "st(1)", "memory");
    return reply;
}
unsigned UpStatus(unsigned reply, const volatile UprightVector& up) {
    const auto& half = *reinterpret_cast<const volatile float*>(NFS_AT(sharedGeneralHalf));
    asm volatile("flds %[y]\n\tfcomps %[half]\n\tfnstsw %%ax"
        : "+a"(reply) : [y] "m"(up.y), [half] "m"(half) : "st", "memory");
    return reply;
}
bool BelowHalf(unsigned status) {
    // Native TEST AH,05 / JP refuses even parity, including unordered.
    return __builtin_parity((status >> 8) & 5u) != 0;
}
void AddElapsed(volatile float& timer, const volatile float& elapsed) {
    asm volatile("flds %[elapsed]\n\tfadds %[timer]\n\tfstps %[timer]"
        : [timer] "+m"(timer) : [elapsed] "m"(elapsed) : "st", "memory");
}
unsigned TimerStatus(unsigned reply, const volatile float& timer) {
    const auto& limit = *reinterpret_cast<const volatile float*>(NFS_AT(sharedCarAndMathFloat6));
    asm volatile("flds %[timer]\n\tfcomps %[limit]\n\tfnstsw %%ax"
        : "+a"(reply) : [timer] "m"(timer), [limit] "m"(limit) : "st", "memory");
    return reply;
}
}  // namespace

unsigned DamageCopCar::CheckUpright(DamageCopCar* subject, const volatile float& elapsed,
                                    volatile unsigned& savedECX) {
    DamageCopCar* const self = Opaque(subject);
    const unsigned address = Address(self);
    void* const wheels = stl::SortedFindValue8(
        reinterpret_cast<void*>(Read(Read(address + 0x34) + 4)), CodeAddress(0x00404040u));
    unsigned reply = Address(wheels);
    if (wheels == nullptr) return reply;
    void* const body = stl::SortedFindValue8(
        reinterpret_cast<void*>(Read(Read(address + 0x34) + 4)), CodeAddress(0x004039c0u));
    reply = Address(body);
    if (body == nullptr) return reply;
    reply = Invoke(body, 0x1c);
    if ((reply & 0xffu) == 0) return reply;

    bool growing = false;
    const unsigned down = Invoke(wheels, 0x4c);
    // Native [originalESP-4] starts as saved self, then holds count4C. Capture
    // the fresh table before overwriting that actual cell; its slot is read
    // afterwards, so aliases with the table or slot preserve their order.
    const unsigned countTable = Read(Address(wheels));
    savedECX = down;
    using CountCallback = unsigned NFS_THISCALL(void*);
    reply = reinterpret_cast<CountCallback*>(Read(countTable + 8))(wheels);
    if (savedECX != reply) {
        reply = Invoke(body, 0xa0);
        const auto* const up = reinterpret_cast<const volatile UprightVector*>(reply);
        reply = Invoke(body, 0x80);
        const auto* const axis = reinterpret_cast<const volatile UprightVector*>(reply);
        reply = DotStatus(reply, *up, *axis);
        if (BelowHalf(reply)) {
            reply = UpStatus(reply, *up);
            if (BelowHalf(reply)) {
                growing = true;
                AddElapsed(self->uprightTime, elapsed);
            }
        }
    }
    if (!growing) Write(address + 0xb8, 0);
    reply = TimerStatus(reply, self->uprightTime);
    if ((reply & 0x4100u) == 0) {
        reply = Invoke(reinterpret_cast<void*>(address + 0x4c), 0x1c);
    }
    if (!growing) return reply;

    void* const owner = reinterpret_cast<void*>(Read(address + 0x34));
    reply = Invoke(owner, 0x80);
    reply = Invoke(reinterpret_cast<void*>(reply), 0x14);
    using Handler = void*(void*);
    void* const handler = CodeAt<Handler>(0x00634f00u)(reinterpret_cast<void*>(reply));
    reply = Address(handler);
    if (handler == nullptr) return reply;
    void* const first = sim::SimulationObjectIndexSlots::FirstObject(1u);
    reply = sim::RegisteredInterface::SharesRegistry(handler, first);
    if ((reply & 0xffu) != 0) {
        reply = Invoke(reinterpret_cast<void*>(address + 0x4c), 0x1c);
    }
    return reply;
}

unsigned DamageCopCar::OnTaskIncoming(DamageCopCar* subject,
                                       const volatile unsigned* arguments) {
    DamageCopCar* const self = Opaque(subject);
    const unsigned address = Address(self);
    const auto* const cells = reinterpret_cast<const volatile Word*>(arguments);
    unsigned reply = cells[0];
    if (reply != Read(address + 0xbc)) return reply & 0xffffff00u;
    reply = Invoke(reinterpret_cast<void*>(address + 0x4c), 0x18);
    if ((reply & 0xffu) != 0) return (reply & 0xffffff00u) | 1u;
    reply = Invoke(reinterpret_cast<void*>(Read(address + 0x48)), 0xbc);
    if ((reply & 0xffu) != 0) return (reply & 0xffffff00u) | 1u;
    reply = Read(::nfs::sim::CinematicDirectorAddress());
    if (reply != 0) return (reply & 0xffffff00u) | 1u;
    reply = (reply & 0xffffff00u) | ReadByte(address + 0x2d);
    if ((reply & 0xffu) != 0) return (reply & 0xffffff00u) | 1u;
    const unsigned elapsedBits = cells[1];
    reply = CheckUprightEntry(self, elapsedBits);
    return (reply & 0xffffff00u) | 1u;
}

unsigned NFS_THISCALL DamageCopCar::CheckUprightEntry(DamageCopCar*, unsigned) {
    asm volatile("push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "mov %%esp,%%edx\n\tlea 8(%%esp),%%eax\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "pop %%ecx\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        : : [body] "i"(&DamageCopCar::CheckUpright) : "memory");
}
unsigned NFS_THISCALL DamageCopCar::OnTaskEntry(void*, unsigned, unsigned) {
    asm volatile("lea 4(%%esp),%%eax\n\tlea -8(%%ecx),%%edx\n\t"
                 "push %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\tcall %c[body]\n\t"
                 "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $8"
        : : [body] "i"(&DamageCopCar::OnTaskIncoming) : "memory");
}
}  // namespace nfs::car

NFS_BIND_CODE(0x006b18e0, nfs::car::DamageCopCar::CheckUprightEntry);
NFS_DIAGNOSTIC_CODE(0x006b18e0, nfs::car::DamageCopCar::CheckUprightEntry);
NFS_BIND_CODE(0x006b6730, nfs::car::DamageCopCar::OnTaskEntry);
NFS_DIAGNOSTIC_CODE(0x006b6730, nfs::car::DamageCopCar::OnTaskEntry);
