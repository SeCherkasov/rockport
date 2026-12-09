#if defined(__x86_64__)
#include "game/audio/vehicle/precollision_sound.h"
namespace nfs::audio {
void PreCollisionSound::InitializeEffect() {InitializePreCollisionEffect(*this);}
void PreCollisionSound::OnBarrier(void* subject) {PreCollisionBarrier(*this,subject);}
void PreCollisionSound::OnBarrierHit(void* subject) {PreCollisionBarrierHit(*this,subject);}
}
#else
#include "game/audio/vehicle/precollision_sound.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
// The first three line arguments are pending during these native flag stores.
__attribute__((naked, noinline)) void ResetFade(PreCollisionSound*) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tpushl $0\n\tpushl $1\n\tpushl $0x3f800000\n\t"
        "movb $0, 0x29(%%ecx)\n\tmovb $0, 0x2a(%%ecx)\n\tmovb $0, 0x28(%%ecx)\n\t"
        "pushl $0x3f800000\n\taddl $0x34, %%ecx\n\t"
        "call " NFS_ASM_CODE(4915888) "\n\tret" : : : "memory");
}
__attribute__((naked, noinline)) void StartRunning(PreCollisionSound*) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tpushl $0\n\tpushl $1\n\tpushl $0x3f800000\n\t"
        "movb $1, 0x29(%%ecx)\n\tmovb $0, 0x2a(%%ecx)\n\tmovl $0, 0x2c(%%ecx)\n\t"
        "pushl $0x3f800000\n\taddl $0x34, %%ecx\n\t"
        "call " NFS_ASM_CODE(4915888) "\n\tret" : : : "memory");
}
}
// This shared window is used by the hit event and the running-state timeout.
__attribute__((naked, noinline)) void BeginPreCollisionFade(PreCollisionSound*) {
    asm volatile(
        "pushl %%esi\n\tmovl 8(%%esp), %%esi\n\tmovl 0x48(%%esi), %%eax\n\t"
        "pushl $0\n\tpushl $0x82\n\tpushl $0\n\tpushl %%eax\n\t"
        "leal 0x34(%%esi), %%ecx\n\tmovb $1, 0x2a(%%esi)\n\tmovb $0, 0x29(%%esi)\n\t"
        "call " NFS_ASM_CODE(4915888) "\n\tmovl $0x3ecccccd, 0x30(%%esi)\n\t"
        "popl %%esi\n\tret" : : : "memory");
}
void PreCollisionSound::InitializeEffect() {
    void* const callback = static_cast<volatile PreCollisionSound*>(this)->packedParameters;
    if (callback != nullptr) Field<unsigned>(callback, 0x3c) = 1;
    ResetFade(this);
}
void PreCollisionSound::OnBarrier(void* message) {
    auto* const fields = static_cast<volatile PreCollisionSound*>(this);
    void* const owner = fields->car;
    const unsigned subject = Field<unsigned>(message, 0x10);
    if (subject != Field<unsigned>(owner, 0x10)) return;
    const unsigned char wasRunning = fields->running;
    fields->touched = 1;
    if (wasRunning != 0 || fields->fading != 0) return;
    const float zero = *reinterpret_cast<volatile float*>(NFS_AT(sharedFloatZero));
    if (fields->cooldown == zero) StartRunning(this);
}
void PreCollisionSound::OnBarrierHit(void* message) {
    void* const owner = static_cast<volatile PreCollisionSound*>(this)->car;
    void* const state = Field<void*>(owner, 0x34);
    if (state == nullptr) return;
    const unsigned subject = Field<unsigned>(message, 0x10);
    if (subject == Field<unsigned>(state, 0x230)) BeginPreCollisionFade(this);
}
}  // namespace nfs::audio
#endif
