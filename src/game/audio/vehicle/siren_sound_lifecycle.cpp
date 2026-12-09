#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/vehicle/carsfx_siren.h"
#include "game/audio/legacy/audiomem.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void*);
int RegisterUnderMutex(void*);
namespace {
struct Lifetime { SirenSound* sound; volatile int stage = -1; };
void ReleaseLifetime(void*);
void ReleaseCredit(void* payload) {
    auto& context = *static_cast<Lifetime*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void NFS_THISCALL(void*)>(0x004f5310u)(context.sound);
    else if (stage == 1) CodeAt<void NFS_THISCALL(void*)>(0x004aabb0u)(context.sound);
}
void ReleaseLifetime(void* payload) {
    if (static_cast<Lifetime*>(payload)->stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseLifetime, payload);
}
// 4F6C04..6C12: self is already pending when root-only credit arms.
__attribute__((naked, noinline)) void DropAsset(SirenSound*, volatile int*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%edx\n\tpushl %%eax\n\t"
        "movl $" NFS_ASM_AT(bss_00912270, +0x0, 0x00912270) "+0xb8, %%ecx\n\tmovl $1, (%%edx)\n\t"
        "call " NFS_ASM_CODE(5022768) "\n\tret" : : : "memory");
}
}
SirenSound* SirenSound::Initialize() {
    auto* const fields = static_cast<volatile SirenSound*>(this);
    fields->unk_1c = 0;
    fields->unk_18 = 0;
    fields->car = nullptr;
    fields->levels = nullptr;
    fields->packedParameters = nullptr;
    fields->unk_04 = 0;
    fields->enabled = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    fields->kind = 0;
    fields->table = NFS_AT(rdata_00899664, 0x2f0);
    fields->voice = nullptr;
    fields->stamp = 0;
    return this;
}
SirenSound* SirenSound::Create(unsigned end) {
    const unsigned selectedEnd = end != 0 ? 1u : 0u;
    const unsigned label = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFCF8));
    auto* const sound = static_cast<SirenSound*>(Alloc(0x40,
        reinterpret_cast<const char*>(label), selectedEnd));
    if (sound == nullptr) return nullptr;
    // The inlined factory constructor has its own native store order.
    auto* const fields = static_cast<volatile SirenSound*>(sound);
    fields->enabled = 0;
    fields->unk_04 = 0;
    fields->packedParameters = nullptr;
    fields->levels = nullptr;
    fields->car = nullptr;
    fields->unk_18 = 0;
    fields->unk_1c = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142DC)) = 0;
    *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009142D8)) = 0;
    fields->voice = nullptr;
    fields->table = NFS_AT(rdata_00899664, 0x2f0);
    fields->kind = 0;
    fields->stamp = 0;
    return sound;
}
void SirenSound::Destroy() {
    Lifetime context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Lifetime*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile SirenSound*>(sound);
        fields->table = NFS_AT(rdata_00899664, 0x2f0);
        void* const node = fields->voice;
        context.stage = 0;
        if (node != nullptr) {
            void* const inner = *static_cast<void* volatile*>(node);
            if (inner != nullptr) Guarded_831782(inner);
            RegisterUnderMutex(node);
        }
        fields->voice = nullptr;
        fields->table = NFS_AT(rdata_008983E8);
        DropAsset(sound, &context.stage);
        fields->table = NFS_AT(soundObjectBaseDispatch);
        context.stage = -1;
    }, ReleaseLifetime, &context);
}
SirenSound* SirenSound::Delete(const volatile unsigned& flagsCell) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flagsCell) & 1u) != 0)
        Free(this);
    return this;
}
}  // namespace nfs::audio
