#if defined(__x86_64__)
#include "game/audio/vehicle/carsfx_turbo.h"
namespace nfs::audio {
void TurboSound::Update(const volatile float& step) { UpdateTurboSound(*this, step); }
void TurboSound::PublishLevels() { PublishTurboSoundLevels(*this); }
}
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/audio/vehicle/carsfx_turbo.h"
#include "game/attrib/collections/collection_handle.h"
#include "core/original.h"
#include "game/math/scalar/integer_conversion.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* p, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(p) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using Boost = long double NFS_THISCALL(void*);
long double SampleBoost(void* engine) { auto* const table = Field<Boost**>(engine); return table[19](engine); }
int FixedProduct(int first, int second) { return static_cast<int>(static_cast<unsigned>(first) * static_cast<unsigned>(second)) >> 15; }
int Clamp(int value, int maximum) { if (value < 0) return 0; return value > maximum ? maximum : value; }
void Post(void* voice) {
    void* const listener = Field<void*>(voice);
    if (listener != nullptr) CodeAt<void NFS_THISCALL(void*, void*)>(0x0083179cu)(
        listener, static_cast<unsigned char*>(voice) + 4);
}
// 4F35B9..C4: the Flush word precedes the enabled-byte publication.
__attribute__((naked, noinline)) void InitializeAverage(TurboSound*) {
    asm volatile("movl 4(%%esp), %%ecx\n\tpushl $0\n\t.cfi_adjust_cfa_offset 4\n\t"
        "addl $0x100, %%ecx\n\tmovb $1, -0xf8(%%ecx)\n\t"
        "call " NFS_ASM_CODE(6634416) "\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : : "memory");
}
// Four words are pending and ESI saved before any descriptor word is loaded.
__attribute__((naked, noinline)) void RequestPacket(TurboSound*) {
    asm volatile("movl 4(%%esp), %%ecx\n\tmovl " NFS_ASM_AT(bss_009142A4, +0x0, 0x009142a4) ", %%eax\n\t"
        "pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 6, -8\n\t"
        "pushl $1\n\t.cfi_adjust_cfa_offset 4\n\tpushl $-1\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl $4\n\t.cfi_adjust_cfa_offset 4\n\tpushl $10\n\t.cfi_adjust_cfa_offset 4\n\t"
        "subl $16, %%esp\n\t.cfi_adjust_cfa_offset 16\n\ttestl %%eax, %%eax\n\tmovl %%esp, %%edx\n\t"
        "jnz 1f\n\tmovl 0x18(%%ecx), %%eax\n\taddl $0xf8, %%eax\n\t"
        "1: movl 8(%%eax), %%eax\n\tmovl (%%eax), %%esi\n\tmovl %%esi, (%%edx)\n\t"
        "movl 4(%%eax), %%esi\n\tmovl %%esi, 4(%%edx)\n\tmovl 8(%%eax), %%esi\n\t"
        "movl %%esi, 8(%%edx)\n\tmovl 12(%%eax), %%eax\n\tmovl %%eax, 12(%%edx)\n\t"
        "call " NFS_ASM_CODE(5132992) "\n\t.cfi_adjust_cfa_offset -32\n\t"
        "popl %%esi\n\t.cfi_adjust_cfa_offset -4\n\t.cfi_restore 6\n\tret" : : : "memory");
}
}
void TurboSound::Initialize() {
    auto* const fields = static_cast<volatile TurboSound*>(this);
    void* const packed = fields->packedParameters;
    if (packed != nullptr) Field<unsigned>(packed, 0x3c) = 1;
    void* const holder = fields->attributes;
    fields->unk_12c = 1;
    Field<unsigned>(this, 0xfc) = 0;
    const unsigned key = ::nfs::attrib::HandleGetCollectionKey(
        reinterpret_cast<::nfs::attrib::CollectionHandle*>(holder));
    if (key == 0xeec2271au) { fields->enabled = 0; return; }
    InitializeAverage(this);
    void* const loop = fields->loopVoice;
    fields->state = 0;
    if (loop == nullptr) {
        volatile unsigned cells[5] = {0, 0, 0, 0, 0};
        StartLoop(cells);
    }
    fields->unk_28 = 0;
    fields->flourishing = 0;
    fields->sourceStamp = 0;
    Field<unsigned>(this, 0xfc) = 0;
}
void TurboSound::Request() { RequestPacket(this); }
void TurboSound::Update(const volatile float& stepCell) {
    auto* const fields = static_cast<volatile TurboSound*>(this);
    if (fields->enabled == 0) return;
    if (SampleBoost(fields->engine) > Global<float>(NFS_AT(data_008EFA64)))
        fields->boost = static_cast<float>(SampleBoost(fields->engine) * Global<float>(NFS_AT(earlySharedFloat0p01)));
    else Field<unsigned>(this, 0xfc) = 0;
    const float step = stepCell;
    unsigned bits; __builtin_memcpy(&bits, &step, 4);
    Drive(bits);
    volatile float outgoingStep = step;
    UpdateSpool(outgoingStep);
    switch (fields->state) {
    case 0:
        if (SampleBoost(fields->engine) > Global<float>(NFS_AT(data_008EFA64))) fields->state = 1;
        break;
    case 1:
        if (SampleBoost(fields->engine) < Global<float>(NFS_AT(data_008EFA64))) {
            void* const source = fields->source;
            fields->state = 2;
            volatile unsigned ownerWord = Field<unsigned>(source, 0xcc);
            PlayBlowoff(ownerWord);
            volatile float nextStep = step;
            Field<unsigned>(this, 0x6c) = 0;
            UpdateSpool(nextStep);
        }
        break;
    case 2:
        if (static_cast<unsigned char>(IsDone()) != 0) fields->state = 0;
        break;
    }
}
void TurboSound::PublishLevels() {
    auto* const fields = static_cast<volatile TurboSound*>(this);
    void* const first = fields->blowoffVoice;
    if (first != nullptr) {
        const unsigned variant = fields->variant;
        void* const control = fields->packedParameters;
        int level = 0;
        if (control != nullptr) {
            const unsigned packed = Field<unsigned>(control, 4);
            level = static_cast<int>(variant == 1 ? packed & 0x7fff : (packed >> 16) & 0x7fff);
        }
        int volume = 0;
        if (control != nullptr) {
            void* const world = Global<void*>(NFS_AT(bss_00911FA8));
            void* const inner = Field<void*>(world, 0x24);
            void* const gate = Field<void*>(inner, 0x24);
            const unsigned packed = Field<unsigned>(control);
            if (gate != nullptr) volume = static_cast<int>(packed & 0xffff);
        }
        const int scaled = FixedProduct(fields->blowoffLevel, level);
        const int amount = math::IntegerConversion::ToInt32(static_cast<long double>(scaled) * fields->fadeValue);
        Field<int>(first, 0x10) = Clamp(volume, 0xffff);
        Field<int>(fields->blowoffVoice, 8) = Clamp(amount, 0x7fff);
        Post(fields->blowoffVoice);
    }
    void* const second = fields->loopVoice;
    if (second == nullptr) return;
    void* const control = fields->packedParameters;
    int volume = 0;
    if (control != nullptr) {
        void* const world = Global<void*>(NFS_AT(bss_00911FA8));
        void* const inner = Field<void*>(world, 0x24);
        void* const gate = Field<void*>(inner, 0x24);
        const unsigned packed = Field<unsigned>(control);
        if (gate != nullptr) volume = static_cast<int>(packed & 0xffff);
    }
    const int level = control != nullptr ? static_cast<int>((Field<unsigned>(control) >> 16) & 0x7fff) : 0;
    Field<int>(second, 8) = Clamp(FixedProduct(fields->reward, level), 0x7fff);
    const int firstRate = math::IntegerConversion::ToInt32(static_cast<long double>(fields->fraction) * Global<float>(NFS_AT(sharedFloat1024)));
    Field<int>(fields->loopVoice, 0xc) = Clamp(firstRate, 0x400);
    Field<int>(fields->loopVoice, 0x10) = Clamp(volume, 0xffff);
    const int secondRate = math::IntegerConversion::ToInt32(static_cast<long double>(Field<float>(fields->source, 0x60)) * Global<float>(NFS_AT(rdata_0089913C)));
    Field<int>(fields->loopVoice, 0x14) = Clamp(secondRate, 0x400);
    const int period = math::IntegerConversion::ToInt32(Field<float>(fields->source, 0x64));
    Field<int>(fields->loopVoice, 0x18) = Clamp(period, 0x2710);
    Post(fields->loopVoice);
}
}  // namespace nfs::audio

#endif
