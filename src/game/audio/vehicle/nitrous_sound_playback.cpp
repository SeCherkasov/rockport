#if defined(__x86_64__)
#include "game/audio/vehicle/carsfx_nitrous.h"
namespace nfs::audio {
void NitrousSound::StopEffect() { StopNitrousEffect(*this); }
int NitrousSound::PlayEffect(volatile unsigned& mode) { return PlayNitrousEffect(*this, mode); }
void NitrousSound::CreateEngineVoice() { CreateNitrousEngineVoice(*this); }
void NitrousSound::ReleaseVoices() { ReleaseNitrousVoices(*this); }
}
#else
#include "game/sim/cinematic_storage.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/state/audio_feature_gates.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/carsfx_nitrous.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void*);
int NFS_THISCALL Guarded_83179c(void*, void*);
int NFS_THISCALL Guarded_83198b(void*, void*);
int RegisterUnderMutex(void*);
void NFS_THISCALL SetCsisName_4b8db0(void*, void*);
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
struct VoiceCreation {
    NitrousSound* sound;
    volatile unsigned* modeCell;
    void* volatile node = nullptr;
    volatile int stage = -1;
};
void ReleaseEffectCreation(void* payload) {
    auto& context = *static_cast<VoiceCreation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void(void*)>(0x004d67b0u)(context.node);
}
void ReleaseEngineCreation(void* payload) {
    auto& context = *static_cast<VoiceCreation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void(void*)>(0x004d6ac0u)(context.node);
}
// The initial Build arguments are already pending while these stores execute.
// Keep this window local: its caller owns the typed node cleanup stage.
__attribute__((naked, noinline)) int BuildEffect(void*, void*, int) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%ecx\n\tmovl 12(%%esp), %%edx\n\t"
        "pushl %%eax\n\tleal 4(%%eax), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "movl %%edx, 8(%%eax)\n\tmovl $0, 12(%%eax)\n\tmovl $0, 16(%%eax)\n\t"
        "movl $0x61a8, 20(%%eax)\n\tmovl $0, 24(%%eax)\n\t"
        "movl $0x7fff, 28(%%eax)\n\tmovl $0, 32(%%eax)\n\t"
        "call " NFS_ASM_CODE(8592010) "\n\taddl $12, %%esp\n\tret\n\t"
        : : : "memory");
}
__attribute__((naked, noinline)) int BuildEngine(void*, void*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%ecx\n\t"
        "pushl %%eax\n\tleal 4(%%eax), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "movl $0, (%%eax)\n\tmovl $0, 4(%%eax)\n\tmovl $0, 8(%%eax)\n\t"
        "movl $0, 12(%%eax)\n\tmovl $0x61a8, 16(%%eax)\n\tmovl $0, 20(%%eax)\n\t"
        "movl $0x7fff, 24(%%eax)\n\tmovl $0, 28(%%eax)\n\t"
        "call " NFS_ASM_CODE(8592010) "\n\taddl $12, %%esp\n\tret\n\t"
        : : : "memory");
}
void RetryNode(void* type, void* node, void* request) {
    void* const parameters = reinterpret_cast<void*>(reinterpret_cast<unsigned>(node) + 4);
    using Build = int(void*, void*, void*);
    Guarded_83198b(type, request);
    CodeAt<Build>(0x00831a8au)(type, parameters, node);
}
}
int NitrousSound::Clamp(int value, int high) {
    if (value < 0) return 0;
    return value > high ? high : value;
}
int NitrousSound::GatedLowHalf(void* packed) {
    if (packed == nullptr) return 0;
    void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    void* const gate = Field<void*>(world, 0x24);
    const int open = Field<int>(gate, 0x24);
    // The packed word is read even when the preceding gate comparison is zero.
    const unsigned word = Field<unsigned>(packed);
    return open != 0 ? static_cast<int>(word & 0xffffu) : 0;
}
void NitrousSound::ReleaseNode(void* node) {
    void* const inner = Field<void*>(node);
    if (inner != nullptr) Guarded_831782(inner);
    RegisterUnderMutex(node);
}
void NitrousSound::StopEffect() {
    auto* const fields = static_cast<volatile NitrousSound*>(this);
    Field<unsigned>(fields->levels, 4) = 0;
    void* const first = fields->effectVoice;
    if (first == nullptr) return;
    Field<unsigned>(first, 0x10) = 1;
    void* const node = fields->effectVoice;
    void* const inner = Field<void*>(node);
    if (inner != nullptr)
        Guarded_83179c(inner, reinterpret_cast<void*>(reinterpret_cast<unsigned>(node) + 4));
}
int NitrousSound::PlayEffect(volatile unsigned& modeCell) {
    VoiceCreation context{this, &modeCell};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<VoiceCreation*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile NitrousSound*>(sound);
        if (fields->enabled == 0 ||
            *reinterpret_cast<volatile int*>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) != 1) return;
        void* const packed = fields->packedParameters;
        const int level = packed != nullptr ? (Field<unsigned>(packed) >> 16) & 0x7fff : 0;
        void* const old = fields->effectVoice;
        if (old != nullptr) {
            sound->ReleaseNode(old);
            fields->effectVoice = nullptr;
        }
        void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        SetCsisName_4b8db0(world, sound);
        context.node = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x28);
        context.stage = 0;
        void* const node = context.node;
        if (node != nullptr) {
            const int gated = sound->GatedLowHalf(fields->packedParameters);
            const int mode = static_cast<int>(*context.modeCell);
            Field<int>(node, 4) = sound->Clamp(mode, 2);
            Field<int>(node, 8) = sound->Clamp(level, 0x7fff);
            void* const type = reinterpret_cast<void*>(NFS_AT(bss_0091480C));
            if (BuildEffect(node, type, sound->Clamp(gated, 0xffff)) < 0)
                RetryNode(type, node, reinterpret_cast<void*>(NFS_AT(data_008F02D8)));
        }
        fields->effectVoice = node;
        // Native deliberately dereferences the published node on the null path too.
        void* const inner = Field<void*>(node);
        context.stage = -1;
        // The original reuses its actual first incoming word as the claims output.
        *context.modeCell = 0;
        if (inner != nullptr)
            MessageBankNodeLists::ReadReferenceCount(inner, context.modeCell);
        const int muted = *reinterpret_cast<volatile int*>(::nfs::sim::CinematicDirectorAddress());
        Field<unsigned>(fields->levels, 4) = muted != 0 ? 0 : 0x7fff;
    }, ReleaseEffectCreation, &context);
    return 0;
}
void NitrousSound::CreateEngineVoice() {
    VoiceCreation context{this, nullptr};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<VoiceCreation*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile NitrousSound*>(sound);
        void* const carState = Field<void*>(fields->car, 0x34);
        Field<unsigned char>(carState, 0xb0) = 0;
        void* const old = fields->engineVoice;
        if (old != nullptr) {
            sound->ReleaseNode(old);
            fields->engineVoice = nullptr;
        }
        void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        SetCsisName_4b8db0(world, sound);
        context.node = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x24);
        context.stage = 0;
        void* const node = context.node;
        if (node != nullptr) {
            void* const type = reinterpret_cast<void*>(NFS_AT(bss_00914894));
            if (BuildEngine(node, type) < 0)
                RetryNode(type, node, reinterpret_cast<void*>(NFS_AT(data_008F02E0)));
        }
        fields->engineVoice = node;
        const int muted = *reinterpret_cast<volatile int*>(::nfs::sim::CinematicDirectorAddress());
        Field<unsigned>(fields->levels, 8) = muted != 0 ? 0 : 0x7fff;
        context.stage = -1;
    }, ReleaseEngineCreation, &context);
}
}  // namespace nfs::audio

#endif
