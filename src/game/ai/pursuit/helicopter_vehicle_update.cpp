#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/sim/interface_index_storage.h"
#include "game/ai/pursuit/aivehiclehelicopter.h"
#include "game/ai/targets/target.h"
#include "game/ai/vehicles/aivehicleworldcollision.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/ai/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::ai {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using ObjectReply = void* NFS_THISCALL(void*);
void* SessionForHelicopterUpdate() {
    if (Global<unsigned>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerCountOffset)) == 0u)
        return Opaque(static_cast<void*>(nullptr));
    return *Global<void**>(::nfs::sim::RegisteredInterfaceIndices::Address(::nfs::sim::kWorldPlayerWordsOffset));
}
void* ReadObjectSlot(void* object, unsigned offset) {
    auto* const table = *static_cast<void***>(object);
    return reinterpret_cast<ObjectReply*>(table[offset / 4])(object);
}
}

// Hold the first incoming word through callbacks. The timer separately
// reloads the original physical word at 42ADEE; transform rows are private.
struct AIVehicleHelicopter::UpdateState {
    unsigned elapsed;
    const float* reference;
    unsigned transform[15];
};

__attribute__((noipa, force_align_arg_pointer))
void AIVehicleHelicopter::ExecuteUpdate(AIVehicleHelicopter* self,
                                       const volatile unsigned* elapsedCell) {
    UpdateState state;
    state.elapsed = *elapsedCell;
    asm volatile("" : "+r"(state.elapsed) : : "memory");
    AIVehiclePursuit::Update(&self->base, state.elapsed);
    self->RefreshUpdateTarget();
    self->RefreshBoundaryState(*elapsedCell);
    BurnFuel(self, state.elapsed);
    self->ForwardUpdateElapsed(state.elapsed);
    self->MatchGroundHeight(state);
}

void AIVehicleHelicopter::RefreshUpdateTarget() {
    void* subject = ReadObjectSlot(SessionForHelicopterUpdate(), 4);
    asm volatile("" : "+r"(subject) : : "memory");
    auto* component = reinterpret_cast<unsigned char*>(this) + 0x4c;
    void* const target = ReadObjectSlot(component, 0x64);
    static_cast<AITarget*>(target)->AcquireVehicle(subject);
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AIVehicleHelicopter::RefreshBoundaryState(const volatile unsigned& elapsed) {
    auto* self = this;
    const volatile unsigned frameAnchor = 0;
    // Capture volume after FADD but before the timer's F32 publication. When
    // enabled, reload volume after the mover callback, before the test packet.
    asm volatile("lea %[anchor],%%eax\n\tflds %[elapsed]\n\tfadds 0xb0(%%esi)\n\t"
        "mov 0xa0(%%esi),%%ecx\n\tfstps 0xb0(%%esi)\n\t"
        "cmpb $0,0x2c(%%ecx)\n\tje 1f\n\tmov 0xd0(%%esi),%%ecx\n\t"
        "mov (%%ecx),%%edx\n\tcall *4(%%edx)\n\tmov 0xa0(%%esi),%%ecx\n\t"
        "add $0x10,%%ecx\n\tpush %%ecx\n\tpush %%eax\n\tmov %%esi,%%ecx\n\t"
        "call %P[within]\n\tnegb %%al\n\tsbbb %%al,%%al\n\tincb %%al\n\t"
        "movb %%al,0xa6(%%esi)\n1:"
        : "+S"(self)
        : [anchor] "m"(frameAnchor), [elapsed] "m"(elapsed),
          [within] "i"(&AIVehicle_WorldCollision)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AIVehicleHelicopter::ForwardUpdateElapsed(unsigned elapsed) {
    auto* self = this;
    const volatile unsigned frameAnchor = 0;
    // Forward the held DWORD without an early floating-point transport.
    asm volatile("lea %[anchor],%%eax\n\tmov 0xb8(%%esi),%%ecx\n\t"
        "test %%ecx,%%ecx\n\tje 1f\n\tmov (%%ecx),%%edx\n\t"
        "push %[elapsed]\n\tcall *8(%%edx)\n1:"
        : "+S"(self)
        : [anchor] "m"(frameAnchor), [elapsed] "r"(elapsed)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void AIVehicleHelicopter::MatchGroundHeight(UpdateState& state) {
    void* const holder = base.base.base.field_34;
    void* const inner = ReadObjectSlot(holder, 0x54);
    state.reference = static_cast<const float*>(ReadObjectSlot(inner, 0x20));
    auto* component = reinterpret_cast<unsigned char*>(this) + 0x4c;
    void* const owner = ReadObjectSlot(component, 4);
    const auto* source = static_cast<const unsigned*>(ReadObjectSlot(owner, 0x4c));
    CopyWords(state.transform, source, 15u);
    auto* self = this;
    const float* reference = state.reference;
    unsigned* rows = state.transform;
    const volatile unsigned frameAnchor = 0;
    // Accepted 768200 is thiscall1. Retain its ST0 answer through the equal-only
    // gate: unordered continues, equal pops it. Round the final expression once
    // into the pending slot38 argument.
    asm volatile("lea %[anchor],%%eax\n\tpush %%edi\n\tmov %%ebx,%%ecx\n\t"
        "call " NFS_ASM_CODE(7766528) "\n\tflds %[zero]\n\tfld %%st(1)\n\t"
        "fucompp\n\tfnstsw %%ax\n\ttestb $0x44,%%ah\n\tjnp 1f\n\t"
        "fadds %[offset]\n\tmov 0x7a4(%%esi),%%eax\n\t"
        "lea 0x7a4(%%esi),%%ecx\n\tpush %%ecx\n\tfsubrs 4(%%edi)\n\t"
        "fmuls %[scale]\n\tfsubrs %[one]\n\tfstps (%%esp)\n\t"
        "call *0x38(%%eax)\n\tjmp 2f\n1:\n\tfstp %%st(0)\n2:"
        : "+S"(self), "+D"(reference), "+b"(rows)
        : [anchor] "m"(frameAnchor),
          [zero] "m"(Global<const volatile float>(NFS_AT(sharedFloatZero))),
          [offset] "m"(Global<const volatile float>(NFS_AT(earlySharedFloatFive))),
          [scale] "m"(Global<const volatile float>(NFS_AT(sharedFloat0p025))),
          [one] "m"(Global<const volatile float>(NFS_AT(sharedUnitAndBaseInterface)))
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

__attribute__((naked, noipa))
void NFS_THISCALL AIVehicleHelicopter::Update(AIVehicleHelicopter*, float) {
    asm volatile("lea 4(%%esp),%%edx\n\tpush %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P[run]\n\t"
        "add $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : [run] "i"(&ExecuteUpdate) : "memory");
}
}

NFS_BIND_CODE(0x0042ADB0, nfs::ai::AIVehicleHelicopter::Update);
NFS_DIAGNOSTIC_CODE(0x0042ADB0, nfs::ai::AIVehicleHelicopter::Update);
