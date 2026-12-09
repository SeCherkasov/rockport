#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/windweather_sound.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
struct Creation {
    WindWeatherSound* sound;
    WindWeatherRecord* volatile raw = nullptr;
    volatile int stage = -1;
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<Creation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    // Native 8CEBCC releases the saved allocation, independently of owner30.
    if (stage == 0) CodeAt<void(void*)>(0x004d4f90u)(context.raw);
}
// 4DBBD9..4DBBEB keeps Build3 outgoing across the selective parameter stores.
__attribute__((naked, noipa)) int BuildInitial(WindWeatherRecord*) {
    asm volatile("movl 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tleal 4(%%eax), %%edx\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $" NFS_ASM_AT(bss_009147D4, +0x0, 0x009147d4) "\n\t.cfi_adjust_cfa_offset 4\n\t"
        "movl $0, 4(%%eax)\n\tmovl $0, 8(%%eax)\n\t"
        "movl $0, 0xc(%%eax)\n\tmovl $0, 0x10(%%eax)\n\t"
        "call " NFS_ASM_CODE(8592010) "\n\taddl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret" : : : "memory");
}
}
void WindWeatherSound::Play() {
    Creation context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Creation*>(payload);
        auto* const fields = static_cast<volatile WindWeatherSound*>(context.sound);
        void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        CodeAt<void NFS_THISCALL(void*, const char*)>(0x004ae980u)(
            world, reinterpret_cast<const char*>(NFS_AT(rdata_00898788, 4)));
        auto* raw = static_cast<WindWeatherRecord*>(
            ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x14));
        context.raw = raw;
        context.stage = 0;  // Arm only after allocation, even for null.
        if (raw != nullptr) {
            if (BuildInitial(raw) < 0) {
                void* const device = reinterpret_cast<void*>(NFS_AT(bss_009147D4));
                CodeAt<int NFS_THISCALL(void*, void*)>(0x0083198bu)(
                    device, reinterpret_cast<void*>(NFS_AT(data_008F02A0)));
                CodeAt<int(void*, void*, void*)>(0x00831a8au)(
                    device, reinterpret_cast<unsigned char*>(raw) + 4, raw);
            }
        } else {
            // The native null path still publishes and reads the null record.
            raw = Opaque<WindWeatherRecord*>(nullptr);
        }
        fields->record = raw;
        void* const inner = Field<void*>(raw);
        context.stage = -1;  // The ID callback owns no allocation credit.
        unsigned answer = 0;
        if (inner != nullptr)
            MessageBankNodeLists::ReadReferenceCount(inner, &answer);
        fields->voiceId = answer;
    }, ReleaseCreation, &context);
}
}  // namespace nfs::audio
