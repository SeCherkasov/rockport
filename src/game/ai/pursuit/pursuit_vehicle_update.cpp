#include "core/original_data/shared/shared_float_operands.h"
#include "game/ai/vehicles/aivehicle.h"
#include "game/ai/pursuit/aivehiclepursuit.h"
#include "game/ai/pursuit/cop_car_interfaces.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
void* VehicleAI(AIVehiclePursuit* self) { return reinterpret_cast<unsigned char*>(self) + 0x4c; }
void* PursuitAI(AIVehiclePursuit* self) { return &self->field_758; }
}
struct AIVehiclePursuit::ClockOffer {
    const copcar::VehicleAITable* vehicleTable;
    const copcar::PursuitTable* pursuitTable;
};
void AIVehiclePursuit::StepVehicle(unsigned elapsedWord) {
    AIVehicle::Update(reinterpret_cast<AIVehicle*>(this), elapsedWord);
    copcar::TableOf<copcar::RootTable>(this).update(this, elapsedWord);
}
void AIVehiclePursuit::ResetPursuitClocks() {
    // Native42AD2B uses raw stores, without touching the x87 stack.
    volatile unsigned raw = 0x3e800000u;
    const unsigned word = raw;
    __builtin_memcpy(&field_798, &word, 4);
    __builtin_memcpy(pad_79c, &word, 4);
}
bool AIVehiclePursuit::AdvancePursuitClock(const volatile unsigned& elapsedWord,
                                         ClockOffer& offer) {
    unsigned fire;
    // FST keeps the clock sum wide. The second FLD reads the actual cell
    // again, after the first store; the tables precede the final clock store.
    asm volatile(
        "flds %[elapsed]\n\t"
        "fadds %[clock]\n\t"
        "fsts %[clock]\n\t"
        "flds %[elapsed]\n\t"
        "fadds %[accumulator]\n\t"
        "fstps %[accumulator]\n\t"
        "fcoms %[threshold]\n\t"
        "fnstsw %%ax\n\t"
        "testb $1, %%ah\n\t"
        "jnz 1f\n\t"
        "fsubs %[threshold]\n\t"
        "movl 76(%[self]), %%edx\n\t"
        "movl 1880(%[self]), %%ecx\n\t"
        "fstps %[clock]\n\t"
        "movl %%edx, %[vehicleTable]\n\t"
        "movl %%ecx, %[pursuitTable]\n\t"
        "movl $1, %[fire]\n\t"
        "jmp 2f\n\t"
        "1: fstp %%st(0)\n\t"
        "movl $0, %[fire]\n\t"
        "2:"
        : [clock] "+m"(pad_79c), [accumulator] "+m"(field_798),
          [fire] "=m"(fire), [vehicleTable] "=m"(offer.vehicleTable),
          [pursuitTable] "=m"(offer.pursuitTable)
        : [elapsed] "m"(elapsedWord), [threshold] "m"(NFS_OBJ(sharedFloatQuarter)),
          [self] "r"(this)
        : "eax", "ecx", "edx", "st", "st(1)", "cc", "memory");
    return fire != 0;
}
void AIVehiclePursuit::OfferCurrentTarget(ClockOffer& offer) {
    void* const vehicle = VehicleAI(this);
    void* const target = offer.vehicleTable->target(vehicle);
    void* const pursuit = PursuitAI(this);
    if (offer.pursuitTable->accept(pursuit, target) != 0) {
        const unsigned word = 0xbe800000u;
        __builtin_memcpy(&field_798, &word, 4);
    }
}
void AIVehiclePursuit::UpdateArgument(AIVehiclePursuit* self,
                                      const volatile unsigned& elapsedWord) {
    const unsigned snapshot = elapsedWord;
    self->StepVehicle(snapshot);
    if (self->field_760 == 0) { self->ResetPursuitClocks(); return; }
    void* const vehicle = VehicleAI(self);
    auto* const target = static_cast<unsigned char*>(
        copcar::TableOf<copcar::VehicleAITable>(vehicle).target(vehicle));
    if (*reinterpret_cast<volatile unsigned char*>(target + 0x2c) == 0) {
        self->ResetPursuitClocks();
        return;
    }
    ClockOffer offer;
    if (self->AdvancePursuitClock(elapsedWord, offer)) self->OfferCurrentTarget(offer);
}
void NFS_THISCALL AIVehiclePursuit::Update(AIVehiclePursuit*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
                 "call %P0\n\tleal 8(%%esp), %%esp\n\tret $4"
                 : : "i"(&UpdateArgument) : "memory");
}
}  // namespace nfs::ai

NFS_BIND_CODE(0x0042ac90, nfs::ai::AIVehiclePursuit::Update);
NFS_DIAGNOSTIC_CODE(0x0042ac90, nfs::ai::AIVehiclePursuit::Update);
