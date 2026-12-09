#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/math/scalar/turn_units.h"
#include "game/ai/vehicles/aivehiclepid.h"
#include "game/ai/vehicles/steering_graphs.h"
#include "game/ai/controllers/pid_error.h"
#include "game/ai/pursuit/vehicle_update_interfaces.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/scalar/inverse_trigonometry.h"
#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
void Scale3(const float*, float, float*);
void Subtract3(const float*, const float*, float*);
void UMath_Cross(const float*, const float*, float*);
void UMath_ScaleAdd(const float*, float, const float*, float*);
float Clamp_401d70(float, float, float);
float UMath_Bound(float, float);
float LargerThenCapped(float, float, float);
long double NFS_THISCALL TableGetValue_6533b0(const void*, float);
long double NFS_THISCALL InterpolateKeyedTable(const void*, float);
}
namespace nfs::ai {
void NFS_THISCALL OnSteering_42a390(void*, unsigned);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
using Normalise = float*(const float*, float*);
using Cross = void(const float*, const float*, float*);
using RawScale = void(const float*, unsigned, float*);
using RawScaleAdd = void(const float*, unsigned, const float*, float*);
using RawClamp = long double(unsigned, unsigned, unsigned);
using RawTable = long double NFS_THISCALL(const void*, unsigned);
struct ErrorMix {
    void* heading;
    void* course;
    unsigned current;
    unsigned integral;
    unsigned scaledIntegral;
    unsigned signedDerivative;
    unsigned spanFrom;
};
static_assert(offsetof(ErrorMix, current) == 8);
static_assert(offsetof(ErrorMix, signedDerivative) == 20);
void StoreRounded(long double value, volatile unsigned& word) {
    asm volatile("fstps %0" : "=m"(word) : "t"(value) : "st", "memory");
}
bool Stationary(AIVehiclePid* self, const volatile unsigned& speed) {
    unsigned stopped;
    asm volatile(
        "flds " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tflds 0x84(%%esi)\n\tfucompp\n\tfnstsw %%ax\n\t"
        "testb $0x44, %%ah\n\tjp 1f\n\tflds %[speed]\n\tfcomps " NFS_ASM_AT(sharedUnitAndBaseInterface, +0x0, 0x0089096c) "\n\t"
        "fnstsw %%ax\n\ttestb $5, %%ah\n\tjp 1f\n\tmovl $1, %%eax\n\tjmp 2f\n"
        "1: xorl %%eax, %%eax\n2:"
        : "=&a"(stopped) : "S"(self), [speed] "m"(speed) : "cc", "memory", "st", "st(1)");
    return stopped != 0;
}
void GatherToward(AIVehiclePid* self, void* owner, float* toward) {
    // The output word for Subtract3 is already pending under the position call.
    asm volatile(
        "movl (%%eax), %%edx\n\tpushl %%edi\n\tmovl %%eax, %%ecx\n\tcall *0x60(%%edx)\n\t"
        "pushl %%eax\n\tleal 0x88(%%esi), %%eax\n\tpushl %%eax\n\t"
        "call " NFS_ASM_CODE(4201696) "\n\taddl $12, %%esp"
        : "+a"(owner) : "S"(self), "D"(toward)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void SnapshotVelocity(const float* source, float* velocity, const volatile unsigned& speed) {
    asm volatile(
        "flds %[speed]\n\tmovl (%%eax), %%ecx\n\tfcomps " NFS_ASM_AT(earlySharedFloat0p01, +0x0, 0x00890dc4) "\n\t"
        "movl 4(%%eax), %%edx\n\tmovl 8(%%eax), %%eax\n\tmovl %%eax, 8(%%edi)\n\t"
        "fnstsw %%ax\n\tmovl %%edx, 4(%%edi)\n\tmovl %%ecx, (%%edi)\n\t"
        "testb $0x41, %%ah\n\tmovl $0, 4(%%edi)\n\tjne 1f\n\t"
        "pushl %%edi\n\tpushl %%edi\n\tcall " NFS_ASM_CODE(4259360) "\n\taddl $8, %%esp\n1:"
        : "+a"(source) : "D"(velocity), [speed] "m"(speed)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
template<unsigned ErrorOffset>
void RecordAngle(AIVehiclePid* self, unsigned sample, unsigned step) {
    const long double angle = math::ArcSine(math::UMath_Bound(driver::Float(sample), 1.0f));
    auto* const error = driver::Cell<PidError* volatile>(self, ErrorOffset);
    volatile unsigned rounded;
    StoreRounded(angle * NFS_OBJ(sharedUnitAndBaseInterface, .unity), rounded);
    error->Record(rounded, step, 0, 0);
}
void MixIntegrals(AIVehiclePid* self, ErrorMix& mix) {
    // Native leaves the clamp limits below both Integral callbacks. Current
    // error and the first integral contribution round at their original stores.
    asm volatile(
        "movl 0x740(%%esi), %%edi\n\tflds 0x7c(%%edi)\n\tmovl 0x73c(%%esi), %%eax\n\t"
        "fmuls " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfadds 0x7c(%%eax)\n\t"
        "movl %%eax, (%%ebx)\n\tmovl %%edi, 4(%%ebx)\n\t"
        "pushl $0x3f000000\n\tpushl $0xbf000000\n\tmovl %%edi, %%ecx\n\tfstps 8(%%ebx)\n\t"
        "call " NFS_ASM_CODE(4210496) "\n\tfmuls " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "movl (%%ebx), %%ecx\n\tfstps 16(%%ebx)\n\tcall " NFS_ASM_CODE(4210496) "\n\t"
        "fadds 16(%%ebx)\n\tpushl %%ecx\n\tfstps (%%esp)\n\t"
        "call " NFS_ASM_CODE(4202592) "\n\tfstps 12(%%ebx)\n\taddl $12, %%esp"
        : : "S"(self), "b"(&mix)
        : "eax", "ecx", "edx", "edi", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void PublishMixedErrors(AIVehiclePid* self, ErrorMix& mix, long double third) {
    // The product's AH bit1 also selects negative sign for unordered values.
    // Keep the unrounded third term until the B4 store after the two raw words.
    asm volatile(
        "flds 12(%%edi)\n\tfmul %%st(1), %%st\n\tfcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\t"
        "fld %%st(0)\n\tfnstsw %%ax\n\tfabs\n\ttestb $1, %%ah\n\tje 1f\n\tfchs\n1:\n\t"
        "movl 0x748(%%esi), %%edx\n\tfstps 20(%%edi)\n\tmovl 8(%%edi), %%eax\n\t"
        "movl %%eax, 0xac(%%edx)\n\tmovl 0x748(%%esi), %%ecx\n\tmovl 12(%%edi), %%edx\n\t"
        "movl %%edx, 0xb0(%%ecx)\n\tmovl 0x748(%%esi), %%eax\n\tfstps 0xb4(%%eax)"
        : : "S"(self), "D"(&mix), "t"(third)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)");
}
void SendSteering(void* controls, const driver::ControlsTable* table, unsigned word) {
    // Clamp's third word becomes the actual one-word controls argument.
    asm volatile(
        "pushl $0x3f800000\n\tpushl $0xbf800000\n\tpushl %%eax\n\t"
        "call " NFS_ASM_CODE(4201840) "\n\tfstps 8(%%esp)\n\taddl $8, %%esp\n\t"
        "movl %%edi, %%ecx\n\tcall *0x14(%%esi)"
        : "+a"(word) : "D"(controls), "S"(table)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}
struct AIVehiclePid::Steering {
    void* rate;
    void* owner;
    void* body;
    volatile unsigned speed;
    volatile unsigned angleStep;
    float toward[3];
    float forward[3];
    float velocity[3];
    float blend[3];
    float cross[3];
    ErrorMix mix;
};
bool AIVehiclePid::GatherSteering(Steering& operation) {
    void* const controls = driver::Cell<void* volatile>(this, 0xe0);
    operation.rate = driver::Cell<void* volatile>(this, 0xd8);
    if (controls == nullptr || operation.rate == nullptr) return false;
    driver::TableOf<driver::ControlsTable>(controls).steering(controls, 0);
    void* const fresh = driver::Cell<void* volatile>(this, 0xe0);
    driver::TableOf<driver::ControlsTable>(fresh).auxiliary(fresh, 0);
    void* const vehicle = driver::VehicleAI(this);
    operation.owner = driver::TableOf<driver::ControlVehicleTable>(vehicle).owner(vehicle);
    operation.body = driver::TableOf<driver::ControlOwnerTable>(operation.owner).body(operation.owner);
    operation.speed = driver::RoundedWord(driver::TableOf<driver::ControlBodyTable>(operation.body).speed(operation.body));
    return !Stationary(this, operation.speed);
}
void AIVehiclePid::GatherSteeringAxes(Steering& operation) {
    GatherToward(this, operation.owner, operation.toward);
    operation.toward[1] = 0;
    Named<Normalise>(&math::NormaliseIntoGated)(operation.toward, operation.toward);
    driver::TableOf<driver::ControlBodyTable>(operation.body).forward(operation.body, operation.forward);
    operation.forward[1] = 0;
    Named<Normalise>(&math::NormaliseIntoGated)(operation.forward, operation.forward);
    const float* const velocity = driver::TableOf<driver::ControlBodyTable>(operation.body).velocity(operation.body);
    SnapshotVelocity(velocity, operation.velocity, operation.speed);
    const unsigned weight = driver::RoundedWord(Named<RawClamp>(reinterpret_cast<RawClamp*>(&math::Clamp_401d70))(operation.speed, 0, 0x3f800000));
    const unsigned forwardWeight = driver::RoundedWord(driver::Wide(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) - driver::Float(weight));
    Named<RawScale>(reinterpret_cast<RawScale*>(&math::Scale3))(operation.forward, forwardWeight, operation.blend);
    Named<RawScaleAdd>(reinterpret_cast<RawScaleAdd*>(&math::UMath_ScaleAdd))(operation.velocity, weight, operation.blend, operation.blend);
    Named<Normalise>(&math::NormaliseIntoGated)(operation.blend, operation.blend);
}
void AIVehiclePid::RecordSteeringAngles(Steering& operation, volatile unsigned& step) {
    Named<Cross>(&math::UMath_Cross)(operation.forward, operation.toward, operation.cross);
    operation.angleStep = step;
    const unsigned heading = driver::Cell<unsigned>(operation.cross, 4);
    RecordAngle<0x73c>(this, heading, operation.angleStep);
    Named<Cross>(&math::UMath_Cross)(operation.blend, operation.toward, operation.cross);
    const unsigned course = driver::Cell<unsigned>(operation.cross, 4);
    RecordAngle<0x740>(this, course, operation.angleStep);
}
void AIVehiclePid::MixSteeringErrors(Steering& operation) {
    MixIntegrals(this, operation.mix);
    const unsigned derivative = driver::RoundedWord(
        driver::Wide(driver::Cell<float>(operation.mix.course, 0x5c)) * NFS_OBJ(sharedFloatZero)
        + driver::Cell<float>(operation.mix.heading, 0x5c));
    const long double capped = Named<RawClamp>(reinterpret_cast<RawClamp*>(&math::LargerThenCapped))(derivative, 0xc1200000, 0x41200000);
    PublishMixedErrors(this, operation.mix, capped);
}
void AIVehiclePid::RecordSteeringSpan(Steering& operation, volatile unsigned& step) {
    constexpr auto sample = &math::InterpolateKeyedTable;
    // Actual dt is read after Graph, before its returned ST0 rounds; the floor
    // and dt words remain pending while the destination angle is materialized.
    asm volatile(
        "pushl %%ecx\n\tflds 8(%%edi)\n\tfmuls " NFS_ASM_AT(sharedDegreesPerRadian, +0x0, 0x00890974) "\n\tfabs\n\t"
        "fstps (%%esp)\n\tmovl $%c[graph], %%ecx\n\tcall %P[sample]\n\t"
        "movl (%%ebx), %%ecx\n\tfstps 24(%%edi)\n\tflds 20(%%edi)\n\tfmuls " NFS_ASM_AT(sharedDegreesPerRadian, +0x0, 0x00890974) "\n\t"
        "pushl $0xc7c34f80\n\tpushl %%ecx\n\tpushl %%ecx\n\tmovl 0x748(%%esi), %%ecx\n\t"
        "fstps (%%esp)\n\tpushl 24(%%edi)\n\tcall " NFS_ASM_CODE(4339504)
        : : "S"(this), "D"(&operation.mix), "b"(&step),
            [graph] "i"(SteeringGraphs::SpanAddressOperand()), [sample] "i"(sample)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void AIVehiclePid::RetuneSteering(Steering& operation, volatile unsigned& step) {
    if (!(driver::Float(operation.speed) < NFS_OBJ(earlySharedFloatTen, .value))) return;
    const volatile unsigned key = operation.speed;
    const unsigned derivative = driver::RoundedWord(Named<RawTable>(reinterpret_cast<RawTable*>(&math::TableGetValue_6533b0))(
        reinterpret_cast<const void*>(NFS_AT(data_008EB5D0)), key));
    StoreRounded(Named<RawTable>(reinterpret_cast<RawTable*>(&math::TableGetValue_6533b0))(
        reinterpret_cast<const void*>(NFS_AT(data_008EB5A8)), key), step);
    const long double integral = Named<RawTable>(reinterpret_cast<RawTable*>(&math::TableGetValue_6533b0))(
        reinterpret_cast<const void*>(NFS_AT(data_008EB5BC)), key);
    void* controller = driver::Cell<void* volatile>(this, 0x748);
    const unsigned proportional = step;
    driver::Cell<volatile unsigned>(controller, 0x58) = proportional;
    controller = driver::Cell<void* volatile>(this, 0x748);
    driver::Cell<volatile unsigned>(controller, 0x5c) = derivative;
    controller = driver::Cell<void* volatile>(this, 0x748);
    StoreRounded(integral, driver::Cell<volatile unsigned>(controller, 0x60));
}
void AIVehiclePid::PublishSteering(Steering& operation, volatile unsigned& step) {
    StoreRounded(driver::TableOf<driver::ControlRateTable>(operation.rate).period(operation.rate), step);
    void* gear;
    asm volatile(
        "movl 0x748(%%esi), %%ecx\n\tcall " NFS_ASM_CODE(4234048) "\n\t"
        "flds (%%ebx)\n\tfmuls nfs_math_turn_units\n\tmovl 0xd4(%%esi), %%eax\n\t"
        "movb $0, 0xa8(%%esi)\n\t.intel_syntax noprefix\n\tfdivp st(1), st(0)\n\t.att_syntax prefix\n\tfstps (%%ebx)"
        : "=a"(gear) : "S"(this), "b"(&step)
        : "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
    if (gear != nullptr && driver::TableOf<driver::GearTable>(gear).reversing(gear) != 0) {
        void* const vehicle = driver::VehicleAI(this);
        void* const state = driver::TableOf<driver::ControlVehicleTable>(vehicle).state(vehicle);
        if (driver::TableOf<driver::ControlStateTable>(state).speed(state) < NFS_OBJ(sharedFloatZero)) {
            step = driver::Float(step) < NFS_OBJ(sharedFloatZero) ? 0x3f800000 : 0xbf800000;
        } else step = 0;
    }
    const unsigned word = step;
    void* const controls = driver::Cell<void* volatile>(this, 0xe0);
    const driver::ControlsTable* const table = &driver::TableOf<driver::ControlsTable>(controls);
    asm volatile("" : : : "memory");
    SendSteering(controls, table, word);
}
void AIVehiclePid::UpdateSteeringArgument(volatile unsigned& step) {
    void* const vehicle = driver::VehicleAI(this);
    void* const state = driver::TableOf<driver::ControlVehicleTable>(vehicle).state(vehicle);
    driver::TableOf<driver::ControlStateTable>(state).touch(state);
    if (driver::TableOf<driver::ControlVehicleTable>(vehicle).player(vehicle) != 0) {
        base.UpdateSteering(step);
        return;
    }
    if ((driver::TableOf<driver::ControlVehicleTable>(vehicle).channels(vehicle) & 1) == 0) return;
    Steering operation;
    if (!GatherSteering(operation)) return;
    GatherSteeringAxes(operation);
    RecordSteeringAngles(operation, step);
    MixSteeringErrors(operation);
    RecordSteeringSpan(operation, step);
    RetuneSteering(operation, step);
    PublishSteering(operation, step);
}
struct PidSteeringEntry {
    __attribute__((noipa)) static void Run(AIVehiclePid* self, volatile unsigned& step) { self->UpdateSteeringArgument(step); }
};
__attribute__((naked)) void NFS_THISCALL OnSteering_42a390(void*, unsigned) {
    asm volatile("leal 4(%%esp), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\tcall %P0\n\tleal 8(%%esp), %%esp\n\tret $4"
        : : "i"(&PidSteeringEntry::Run));
}
__attribute__((naked)) void NFS_THISCALL AIVehiclePid::UpdateSteering(unsigned) { asm volatile("jmp %P0" : : "i"(&OnSteering_42a390)); }
}  // namespace nfs::ai
NFS_BIND_CODE(0x0042a390, nfs::ai::OnSteering_42a390);
NFS_DIAGNOSTIC_CODE(0x0042a390, nfs::ai::OnSteering_42a390);
