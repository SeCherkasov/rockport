#include "game/audio/controllers/engine_sound_controller.h"
#include "game/memory/allocation/heap.h"
#include "game/message/events/hermes_handler.h"
#include "platform/runtime_cleanup.h"
#include "core/field.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::math { void* NFS_THISCALL Average_Construct(void*, int); }
namespace nfs::message {
struct Post2_4c0d70; struct Post2_4c0ce0;
template<class Traits> unsigned Post2(unsigned, unsigned, unsigned, unsigned);
}
namespace nfs::audio {
void NFS_THISCALL VehicleDestroyed_4b3bd0(void*, void*);
void NFS_THISCALL SetDefault_4b3cb0(void*, unsigned);
void NFS_THISCALL Reset_4ba2c0(void*, unsigned, unsigned, unsigned);
namespace {
struct Lifetime { EngineSoundController* self; volatile int credit; };
void RestoreBase(EngineSoundController* self) {
    self->base.vtable = NFS_AT_INT(rdata_00896AF0);
    self->base.Destroy();
}
void ReleaseBuiltParts(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    // Original8CDB78: 3->2->1->0->-1, with each credit retired BEFORE cleanup.
    if (state.credit == 3) { state.credit = 2; state.self->rpmSamples.Destroy(); }
    if (state.credit == 2) { state.credit = 1; state.self->unk_78.Destroy(); }
    if (state.credit == 1) { state.credit = 0; state.self->torqueSamples.Destroy(); }
    if (state.credit == 0) { state.credit = -1; RestoreBase(state.self); }
}
// Native4C55B1 pushes capacity before publishing the derived table.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void ConstructTorqueSamples(EngineSoundController* self) {
    asm volatile("pushl $3\n\tmovl %[table],(%%esi)\n\tleal 80(%%esi),%%ecx\n\tcall %P[build]"
        : : "S"(self), [table] "i"(NFS_AT_INT(rdata_00896BF0)),
            [build] "i"(&math::Average_Construct)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
void ConstructParts(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto& self = *state.self;
    self.base.Initialize();
    self.listenerKind = 0;
    state.credit = 0;
    ConstructTorqueSamples(&self);
    state.credit = 1;
    self.unk_78.InitializeEmpty();
    state.credit = 2;
    self.rpmSamples.Initialize(2);
    self.InitializeEnvelopes();
    StoreWord(&self.smoothedRpm, 0, 0u);
    StoreWord(&self.smoothedTorque, 0, 0u);
    state.credit = 3;
    self.InitializeCompression();
    self.RegisterHandlersAndReset();
    state.credit = -1;
}
void DestroyParts(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    auto& self = *state.self;
    self.base.vtable = NFS_AT_INT(rdata_00896BF0);
    state.credit = 3;
    if (self.destroyedHandler != nullptr)
        message::Unsubscribe(reinterpret_cast<unsigned>(self.destroyedHandler));
    if (self.countdownHandler != nullptr)
        message::Unsubscribe(reinterpret_cast<unsigned>(self.countdownHandler));
    ReleaseBuiltParts(payload);
}
}
EngineSoundController* EngineSoundController::Construct() {
    Lifetime state{this, -1};
    platform::RunWithRuntimeCleanup(ConstructParts, ReleaseBuiltParts, &state);
    return this;
}
void EngineSoundController::Destroy() {
    Lifetime state{this, -1};
    platform::RunWithRuntimeCleanup(DestroyParts, ReleaseBuiltParts, &state);
}
EngineSoundController* EngineSoundController::Delete(const volatile unsigned& flags) {
    Destroy();
    const auto& byte = reinterpret_cast<const volatile unsigned char&>(flags);
    if ((byte & 1u) != 0 && this != nullptr) memory::HeapFree(this);
    return this;
}
void EngineSoundController::InitializeEnvelopes() {
    StoreWord(&torqueEnvelope.value, 0, 0u);
    torqueEnvelope.unk_00 = 0; torqueEnvelope.unk_08 = 0;
    torqueEnvelope.unk_0c = 0; StoreWord(&torqueEnvelope.unk_04, 0, 0u);
    torqueEnvelope.unk_10 = 0; torqueEnvelope.active = 1;
    StoreWord(&rpmEnvelope.value, 0, 0u);
    rpmEnvelope.unk_00 = 0; rpmEnvelope.unk_08 = 0; rpmEnvelope.unk_0c = 0;
    StoreWord(&rpmEnvelope.unk_04, 0, 0u); rpmEnvelope.unk_10 = 0; rpmEnvelope.active = 1;
}
void EngineSoundController::InitializeCompression() {
    StoreWord(&compression.value, 0, 0u);
    compression.unk_00 = 0; compression.unk_70 = 0; compression.unk_6c = 0;
    for (unsigned i = 0; i != 6; ++i) {
        compression.unk_1c[i] = 0; compression.unk_34[i] = 0;
        compression.unk_04[i] = 0; compression.unk_4c[i] = 0; compression.unk_54[i] = 0;
    }
}
// Native4C5679..4C5741: both four-word registration packets and the final
// three-word reset packet remain pending during their intervening publications.
__attribute__((noipa, optimize("no-omit-frame-pointer")))
void EngineSoundController::RegisterHandlersAndReset() {
    asm volatile("pushl $0\n\tpushl %%ecx\n\tmovl %%esp,%%eax\n\tpushl %[destroyed]\n\t"
                 "movb $1,456(%%esi)\n\tpushl %%esi\n\tmovl $0x20d60dbf,(%%eax)\n\t"
                 "call %P[first]\n\taddl $16,%%esp\n\tpushl $0\n\tpushl %%ecx\n\t"
                 "movl %%eax,460(%%esi)\n\tmovl %%esp,%%eax\n\tpushl %[countdown]\n\t"
                 "pushl %%esi\n\tmovl $0x20d60dbf,(%%eax)\n\tcall %P[second]\n\t"
                 "movl %%eax,464(%%esi)\n\tmovl $0,44(%%esi)\n\tmovl $0,40(%%esi)\n\t"
                 "movl $0,48(%%esi)\n\tmovb $0,312(%%esi)\n\tmovb $0,212(%%esi)\n\t"
                 "movl $0,260(%%esi)\n\tmovb $0,268(%%esi)\n\tmovl $0,244(%%esi)\n\taddl $16,%%esp\n\t"
                 "movl $0x3f800000,256(%%esi)\n\tmovl $0x3f800000,252(%%esi)\n\t"
                 "movl $0x3f800000,264(%%esi)\n\tmovl $0x3a83126f,248(%%esi)\n\tpushl $1\n\t"
                 "movl $0x3a83126f,220(%%esi)\n\tpushl $0\n\tmovl $0,228(%%esi)\n\t"
                 "movl $0,224(%%esi)\n\tmovl $0,232(%%esi)\n\tmovb $0,240(%%esi)\n\t"
                 "movl $0,236(%%esi)\n\tmovl $0,216(%%esi)\n\tpushl $0\n\tleal 336(%%esi),%%ecx\n\t"
                 "movb $1,334(%%esi)\n\tcall %P[reset]\n\tmovl $0,64(%%esi)\n\t"
                 "movl $0,68(%%esi)\n\tmovl $0,72(%%esi)\n\tmovb $0,213(%%esi)"
        : : "S"(this), [destroyed] "i"(&VehicleDestroyed_4b3bd0), [countdown] "i"(&SetDefault_4b3cb0),
            [first] "i"(&message::Post2<message::Post2_4c0d70>),
            [second] "i"(&message::Post2<message::Post2_4c0ce0>), [reset] "i"(&Reset_4ba2c0)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}
}  // namespace nfs::audio
