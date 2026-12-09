#if defined(__x86_64__)
#include "game/audio/vehicle/carsfx_trafficwoosh.h"
namespace nfs::audio { void TrafficWooshSound::PlaySelected(void* stitch, int index) { PlayTrafficWooshSelected(*this, stitch, index); } void TrafficWooshSound::PublishParameters(StitchEffectVoice* held) { PublishTrafficWooshParameters(*this, held); } }
#else
#include "game/audio/vehicle/carsfx_trafficwoosh.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* NFS_THISCALL cStichWrapper_cStichWrapper(void*, void*);
void NFS_THISCALL ConstructLimits_4abf70(void*);
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(reinterpret_cast<unsigned>(base) + offset);
}
struct Creation {
    void* stitch;
    void* volatile raw = nullptr;
    void* wrapper = nullptr;
    volatile int stage = -1;
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<Creation*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void(void*)>(0x004b0cd0u)(context.raw);
}
// 4E7344..7357: the packet pointer precedes the remaining four stores.
__attribute__((naked, noinline)) void PlayPacket(void*, volatile int*, int) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%eax\n\tmovl 12(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmovl $0, 12(%%eax)\n\tmovl $0, 8(%%eax)\n\t"
        "movl %%edx, (%%eax)\n\tmovl $0, 4(%%eax)\n\t"
        "call " NFS_ASM_CODE(5043488) "\n\t.cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
// 4F00B1..00B6: only block[2] remains after its pointer is pending.
__attribute__((naked, noinline)) void UpdatePacket(void*, volatile int*, int) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%eax\n\tmovl 12(%%esp), %%edx\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tmovl %%edx, 8(%%eax)\n\t"
        "call " NFS_ASM_CODE(5035376) "\n\t.cfi_adjust_cfa_offset -4\n\tret" : : : "memory");
}
}
void TrafficWooshSound::PlaySelected(void* stitch, int index) {
    Creation context{stitch};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<Creation*>(payload);
        void* const stitch = context.stitch;
        // Native stores allocator EAX before credit, including its null result.
        void* const raw = CodeAt<void*(unsigned)>(0x004b0cc0u)(0x6c);
        context.raw = raw;
        context.stage = 0;
        context.wrapper = raw != nullptr ? cStichWrapper_cStichWrapper(raw, stitch) : nullptr;
        context.stage = -1;
    }, ReleaseCreation, &context);
    auto* const fields = static_cast<volatile TrafficWooshSound*>(this);
    void* const wrapper = context.wrapper;
    fields->wrapper = wrapper;
    int packet[6];
    ConstructLimits_4abf70(packet);
    PlayPacket(wrapper, packet, index);
}
void TrafficWooshSound::PublishParameters(void* heldWrapper) {
    auto* const fields = static_cast<volatile TrafficWooshSound*>(this);
    void* const view = fields->packedParameters;
    volatile int packet[6];
    packet[1] = 0x7fff;
    packet[2] = 0x1000;
    packet[0] = 0;
    packet[3] = 0;
    packet[4] = 0;
    packet[5] = 0;
    int low = 0;
    if (view != nullptr) {
        const unsigned raw = Field<unsigned>(view);
        void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        void* const gate = Field<void*>(world, 0x24);
        if (Field<int>(gate, 0x24) != 0) low = static_cast<int>(raw & 0xffffu);
    }
    packet[3] = low;
    packet[1] = view != nullptr ? static_cast<int>((Field<unsigned>(view, 4) >> 16) & 0x7fffu) : 0;
    const int last = view != nullptr ? static_cast<int>(Field<unsigned>(view, 8) & 0x7fffu) : 0;
    UpdatePacket(heldWrapper, packet, last);
}
}  // namespace nfs::audio

#endif
