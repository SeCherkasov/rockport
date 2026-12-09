#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "game/math/scalar/integer_conversion_x87.h"
#include "game/audio/vehicle/carsfx_siren.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
int NFS_THISCALL Guarded_831782(void*);
int NFS_THISCALL Guarded_83198b(void*, void*);
int RegisterUnderMutex(void*);
void NFS_THISCALL SetCsisName_4b8db0(void*, void*);
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
int Clamp(int value, int low, int high) {
    if (value < low) return low;
    return value > high ? high : value;
}
void ReleaseNode(void* node) {
    void* const inner = Field<void*>(node);
    if (inner != nullptr) Guarded_831782(inner);
    RegisterUnderMutex(node);
}
struct ProcessContext {
    SirenSound* sound;
    volatile unsigned savedCell = 0;
    volatile int stage = -1;
};
void ReleaseCreation(void* payload) {
    auto& context = *static_cast<ProcessContext*>(payload);
    const int stage = context.stage;
    context.stage = -1;
    if (stage == 0) CodeAt<void(void*)>(0x004d6470u)(
        reinterpret_cast<void*>(context.savedCell));
}
// 4F0403..0432: Build's three words precede all nine parameter stores.
__attribute__((naked, noinline)) int BuildVoice(void*, void*) {
    asm volatile(
        "movl 4(%%esp), %%eax\n\tmovl 8(%%esp), %%ecx\n\t"
        "pushl %%eax\n\tleal 4(%%eax), %%eax\n\tpushl %%eax\n\tpushl %%ecx\n\t"
        "movl $0, (%%eax)\n\tmovl $0, 4(%%eax)\n\tmovl $0, 8(%%eax)\n\t"
        "movl $0, 12(%%eax)\n\tmovl $0, 16(%%eax)\n\tmovl $0x61a8, 20(%%eax)\n\t"
        "movl $0, 24(%%eax)\n\tmovl $0x7fff, 28(%%eax)\n\tmovl $0, 32(%%eax)\n\t"
        "call " NFS_ASM_CODE(8592010) "\n\taddl $12, %%esp\n\tret" : : : "memory");
}
// 4F0525..053A: retain the distance argument through the first multiply;
// keep both products on x87 until the native ST0-to-integer boundary.
__attribute__((naked, noinline)) int DistanceParameter(const void*) {
    asm volatile(
        "pushl 4(%%esp)\n\tcall " NFS_ASM_CODE(4956240) "\n\t"
        "fmuls " NFS_ASM_AT(rdata_008991C0, +0x0, 0x008991c0) "\n\taddl $4, %%esp\n\t"
        "fmuls " NFS_ASM_AT(sharedFloat1024, +0x0, 0x00898760) "\n\tcall " NFS_ASM_TRUNCATE_X87 "\n\tret"
        : : : "memory");
}
}
void SirenSound::ReleaseVoice() {
    auto* const fields = static_cast<volatile SirenSound*>(this);
    void* const node = fields->voice;
    if (node != nullptr) ReleaseNode(node);
    fields->voice = nullptr;
}
void SirenSound::Process() {
    ProcessContext context{this};
    platform::RunWithRuntimeCleanup([](void* payload) {
        auto& context = *static_cast<ProcessContext*>(payload);
        auto* const sound = context.sound;
        auto* const fields = static_cast<volatile SirenSound*>(sound);
        if (fields->enabled == 0) {
            Field<int>(fields->levels, 0x14) = 0;
            void* const held = fields->voice;
            if (held != nullptr) {
                ReleaseNode(held);
                fields->voice = nullptr;
            }
            return;
        }
        Field<int>(fields->levels, 0x14) = 0x7fff;
        if (fields->voice == nullptr) {
            void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
            SetCsisName_4b8db0(world, sound);
            void* const node = ::nfs::audio::MessageBankRuntime::AllocateNodeLocked(0x28);
            context.savedCell = reinterpret_cast<unsigned>(node);
            context.stage = 0;
            if (node != nullptr) {
                void* const type = reinterpret_cast<void*>(NFS_AT(bss_00914934));
                if (BuildVoice(node, type) < 0) {
                    Guarded_83198b(type, reinterpret_cast<void*>(NFS_AT(data_008F0230)));
                    CodeAt<int(void*, void*, void*)>(0x00831a8au)(type,
                        static_cast<unsigned char*>(node) + 4, node);
                }
            }
            context.stage = -1;
            fields->voice = node;
        }
        void* const initial = fields->voice;
        if (initial == nullptr) return;
        sound->PublishParameters(initial);
        sound->AdvanceState(context.savedCell);
    }, ReleaseCreation, &context);
}
void SirenSound::PublishParameters(void* heldNode) {
    auto* const fields = static_cast<volatile SirenSound*>(this);
    void* packed = fields->packedParameters;
    const int level = packed != nullptr ? static_cast<int>((Field<unsigned>(packed) >> 16) & 0x7fff) : 0;
    Field<int>(heldNode, 4) = Clamp(level, 0, 0x7fff);

    packed = fields->packedParameters;
    int pitch = 0;
    if (packed != nullptr) {
        void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
        const bool open = Field<int>(Field<void*>(world, 0x24), 0x24) != 0;
        const unsigned raw = Field<unsigned>(packed);
        if (open) pitch = static_cast<int>(raw & 0xffff);
    }
    void* const pitchNode = fields->voice;
    Field<int>(pitchNode, 0xc) = Clamp(pitch, 0, 0xffff);

    packed = fields->packedParameters;
    const int scaled = packed != nullptr ? CodeAt<int(int)>(0x004ea620u)(
        static_cast<int>((Field<unsigned>(packed, 4) >> 16) & 0xffff)) : 0;
    void* const offsetNode = fields->voice;
    const int offset = static_cast<int>(static_cast<unsigned>(scaled) - 0x1000u);
    Field<int>(offsetNode, 8) = Clamp(offset, -0x4000, 0x4000);

    void* const car = fields->car;
    void* const record = Field<void*>(car, 0x34);
    const int far = DistanceParameter(static_cast<unsigned char*>(record) + 0x40);
    packed = fields->packedParameters;
    const int spread = packed != nullptr ? static_cast<int>(Field<unsigned>(packed, 8) & 0x7fff) : 0;
    void* const spreadNode = fields->voice;
    Field<int>(spreadNode, 0x24) = Clamp(spread, 0, 0x7fff);
    void* const farNode = fields->voice;
    Field<int>(farNode, 0x10) = Clamp(far, 0, 0x400);
}
}  // namespace nfs::audio
