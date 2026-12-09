#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/vehicle/carsfx_traffichorn.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void*);
int NFS_THISCALL Guarded_83198b(void*, void*);
int RegisterUnderMutex(void*);
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
void ReleaseNode(void* node) {
    void* const inner = Field<void*>(node);
    if (inner != nullptr) Guarded_831782(inner);
    RegisterUnderMutex(node);
}
struct VoiceCreation {
    TrafficHornSound* sound;
    const volatile unsigned* levelCell;
    void* volatile raw = nullptr;
    volatile int stage = -1;
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<VoiceCreation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void(void*)>(0x004d4880u)(context.raw);
}
// 4E6F4D..6F7B: three Build words exist before all nine packet stores.
__attribute__((naked, noinline)) int BuildVoice(void*, void*, int) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%ecx\n\tmovl 12(%%esp), %%edx\n\t"
        "pushl %%eax\n\tleal 4(%%eax), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "movl %%edx, (%%eax)\n\tmovl $0, 4(%%eax)\n\tmovl $0, 8(%%eax)\n\t"
        "movl $0, 12(%%eax)\n\tmovl $0, 16(%%eax)\n\tmovl $0x61a8, 20(%%eax)\n\t"
        "movl $0, 24(%%eax)\n\tmovl $0x7fff, 28(%%eax)\n\tmovl $0, 32(%%eax)\n\t"
        "call " NFS_ASM_CODE(8592010) "\n\taddl $12, %%esp\n\tret" : : : "memory");
}
// The first car read precedes voice publication. Shape0 and then the complete
// line packet stay pending across the global, start-reading and credit stores.
__attribute__((naked, noinline)) void PublishBegin(TrafficHornSound*, void*, volatile int*) {
    asm volatile(
        "pushl %%esi\n\tpushl %%edi\n\tmovl 12(%%esp), %%esi\n\t"
        "movl 16(%%esp), %%edx\n\tmovl 20(%%esp), %%edi\n\t"
        "movl 0x14(%%esi), %%eax\n\tmovl %%edx, 0x2c(%%esi)\n\t"
        "movl 0x3c(%%eax), %%ecx\n\tpushl $0\n\tmovl %%ecx, " NFS_ASM_AT(bss_00914324, +0x0, 0x00914324) "\n\t"
        "movl 0x14(%%esi), %%edx\n\tmovl 0x3c(%%edx), %%eax\n\t"
        "pushl $1\n\tpushl $0x3f800000\n\tpushl $0x3f800000\n\t"
        "leal 0x48(%%esi), %%ecx\n\tmovl $-1, (%%edi)\n\tmovl %%eax, 0x34(%%esi)\n\t"
        "call " NFS_ASM_CODE(4915888) "\n\tmovb $0, 0x64(%%esi)\n\t"
        "popl %%edi\n\tpopl %%esi\n\tret" : : : "memory");
}
// 4DE0E0 and 4E6EA0 have three line words pending before the fading store.
__attribute__((naked, noinline)) void BeginFade(TrafficHornSound*) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tpushl $0\n\tpushl $0x96\n\tpushl $0\n\t"
        "movb $1, 0x64(%%ecx)\n\tpushl $0x3f800000\n\taddl $0x48, %%ecx\n\t"
        "call " NFS_ASM_CODE(4915888) "\n\tret" : : : "memory");
}
}
void TrafficHornSound::ReleaseVoice() {
    auto* const fields = static_cast<volatile TrafficHornSound*>(this);
    void* const node = fields->voice;
    if (node != nullptr) ReleaseNode(node);
    void* const owner = fields->car;
    fields->voice = nullptr;
    fields->forced = 0;
    fields->active = 0;
    const unsigned reading = Field<unsigned>(owner, 0x3c);
    fields->fading = 0;
    Field<unsigned>(this, 0x38) = reading;
}
void TrafficHornSound::EndHonk() { BeginFade(this); }
void TrafficHornSound::FadeIfForced() {
    auto* const fields = static_cast<volatile TrafficHornSound*>(this);
    if (fields->forced != 0 && fields->fading == 0) BeginFade(this);
}
void TrafficHornSound::BeginHonk(const volatile unsigned& levelCell) {
    VoiceCreation context{this, &levelCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<VoiceCreation*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile TrafficHornSound*>(sound);
        void* const old = fields->voice;
        if (old != nullptr) ReleaseNode(old);
        fields->voice = nullptr;
        void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        CodeAt<void NFS_THISCALL(void*, const char*)>(0x004ae980u)(world,
            reinterpret_cast<const char*>(NFS_AT(rdata_00898D90)));
        void* const node = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x28);
        context.raw = node;
        context.stage = 0;
        if (node != nullptr) {
            // 4E6F33 reads the physical incoming word only after allocation.
            int level = static_cast<int>(*context.levelCell);
            if (level < 0) level = 0;
            else if (level > 0x32) level = 0x32;
            void* const type = reinterpret_cast<void*>(NFS_AT(bss_00914924));
            if (BuildVoice(node, type, level) < 0) {
                Guarded_83198b(type, reinterpret_cast<void*>(NFS_AT(data_008F0288)));
                CodeAt<int(void*, void*, void*)>(0x00831a8au)(type,
                    static_cast<unsigned char*>(node) + 4, node);
            }
        }
        PublishBegin(sound, node, &context.stage);
    }, ReleaseCreation, &context);
}
}  // namespace nfs::audio
