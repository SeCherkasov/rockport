#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/time/published_clock_ticks.h"
#include "game/audio/vehicle/carsfx_siren.h"
#include "game/audio/state/audio_feature_gates.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
using Random = long double NFS_THISCALL(void*, float);
// 4DEFA3..B8: store the binary32 timer copy but compare the wide difference.
__attribute__((naked, noinline)) unsigned TimerExpired(SirenSound*, const volatile unsigned*) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tmovl 8(%%esp), %%edx\n\t"
        "flds 0x2c(%%ecx)\n\tfsubs (%%edx)\n\tfsts 0x2c(%%ecx)\n\t"
        "fcomps " NFS_ASM_AT(sharedFloatZero, +0x0, 0x00890968) "\n\tfnstsw %%ax\n\ttestb $5, %%ah\n\t"
        "setnp %%al\n\tmovzbl %%al, %%eax\n\tret" : : : "memory");
}
// 4F0588..059D: preserve current/car read order and reuse the disarmed raw
// allocation cell only after the timer's outgoing word has been pushed.
__attribute__((naked, noinline)) int AdvanceTimer(SirenSound*, volatile unsigned*) {
    asm volatile(
        "movl 4(%%esp), %%ecx\n\tmovl 0x38(%%ecx), %%eax\n\t"
        "movl 0x14(%%ecx), %%edx\n\t"
        "movl %%eax, 0x3c(%%ecx)\n\tmovl 0x40(%%edx), %%eax\n\t"
        "pushl %%eax\n\tmovl 12(%%esp), %%edx\n\tmovl %%eax, (%%edx)\n\tcall " NFS_ASM_CODE(5107616) "\n\tret"
        : : : "memory");
}
}
void SirenSound::InitializeSfx() {
    if (*reinterpret_cast<volatile unsigned*>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) return;
    auto* const fields = static_cast<volatile SirenSound*>(this);
    void* const packed = fields->packedParameters;
    if (packed != nullptr) Field<unsigned>(packed, 0x3c) = 1;
    void* const record = Field<void*>(fields->car, 0x34);
    fields->lowSpeed = Field<float>(record, 0xac) < NFS_OBJ(earlySharedFloat0p01) ? 1 : 0;
    fields->currentState = -1;
    fields->previousState = -1;
    void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    const long double random = CodeAt<Random>(0x004aed10u)(world, 2.0f);
    fields->timer = static_cast<float>(random + NFS_OBJ(sharedFloat6));
}
void SirenSound::UpdateActivation() {
    auto* const fields = static_cast<volatile SirenSound*>(this);
    void* const record = Field<void*>(fields->car, 0x34);
    if (record == nullptr) return;
    const int marker = Field<int>(record, 0x1f4);
    if (marker == -1) fields->enabled = 0;
    else if (fields->currentState != 3) fields->enabled = 1;
    else {
        const unsigned now = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
        const int delta = static_cast<int>(now - fields->stamp);
        const long double elapsed = static_cast<long double>(delta) * NFS_OBJ(sharedQuarterMillisecond);
        fields->enabled = elapsed > NFS_OBJ(earlySharedFloatTen, .value) ? 0 : 1;
    }
    const unsigned char flag = fields->enabled;
    if (marker == -1) {
        if (flag != 0) fields->enabled = 0;
    } else if (flag == 0) fields->enabled = 1;
}
int SirenSound::StepTimer(const volatile unsigned& stepCell) {
    auto* const fields = static_cast<volatile SirenSound*>(this);
    if (TimerExpired(this, &stepCell) == 0 &&
        Field<int>(Field<void*>(fields->car, 0x34), 0x1f4) != 2)
        return fields->currentState;
    void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    fields->timer = static_cast<float>(CodeAt<Random>(0x004aed10u)(world, 3.0f));
    return Field<int>(Field<void*>(fields->car, 0x34), 0x1f4);
}
void SirenSound::AdvanceState(volatile unsigned& savedCell) {
    auto* const fields = static_cast<volatile SirenSound*>(this);
    const int answer = AdvanceTimer(this, &savedCell);
    fields->currentState = answer;
    int published = 0;
    switch (static_cast<unsigned>(answer) + 1u) {
        case 0:
            fields->enabled = 0;
            break;
        case 1:
        case 2:
        case 3:
            published = answer;
            fields->stamp = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
            break;
        case 4:
            published = answer;
            if (fields->previousState != 3)
                fields->stamp = *reinterpret_cast<volatile unsigned*>(NFS_AT(publishedWorldClockTicks));
            break;
        default:
            break;
    }
    void* const output = fields->voice;
    Field<int>(output, 0x14) = published < 0 ? 0 : published > 7 ? 7 : published;
    void* const node = fields->voice;
    void* const inner = Field<void*>(node);
    if (inner != nullptr) CodeAt<void NFS_THISCALL(void*, void*)>(0x0083179cu)(
        inner, static_cast<unsigned char*>(node) + 4);
}
unsigned SirenSound::TypeInfo() { return NFS_AT(data_008EFCF4); }
unsigned SirenSound::TypeName() { return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_008EFCF8)); }
unsigned SirenSound::Controller() { return 0xffffffffu; }
void SirenSound::AttachController() {}
}  // namespace nfs::audio
