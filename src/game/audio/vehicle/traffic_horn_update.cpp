#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/vehicle/carsfx_traffichorn.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::shape20 { long double NFS_THISCALL ScaleRandom_4aed10(void*, float); }
namespace nfs::audio {
bool SlotIsPast(float, int);
int PitchMultiplier_4ea620(unsigned);
int NFS_THISCALL Guarded_83179c(void*, void*);
namespace {
template<class T> volatile T& Field(void* base, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(base) + offset);
}
template<class T> volatile T& Global(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}
long double Wide(float value) { return value; }
int Clamp(int value, int high) {
    if (value < 0) return 0;
    return value > high ? high : value;
}
// 4EFEB0..FECC: random remains wide; the held horn word is pushed before
// adding the duration bias and FSTP32. Begin borrows this outgoing word.
__attribute__((naked, noinline)) void StartTimedHonk(TrafficHornSound*, unsigned) {
    asm volatile(
        "pushl %%esi\n\tpushl %%edi\n\tmovl 12(%%esp), %%esi\n\t"
        "movl 16(%%esp), %%edi\n\tmovl " NFS_ASM_AT(bss_00911FA8, +0x0, 0x00911fa8) ", %%ecx\n\t"
        "pushl $0x40333333\n\tcall " NFS_ASM_CODE(4910352) "\n\tpushl %%edi\n\t"
        "fadds " NFS_ASM_AT(rdata_00897E10, +0x0, 0x00897e10) "\n\tmovl %%esi, %%ecx\n\tfstps 0x30(%%esi)\n\t"
        "call " NFS_ASM_CODE(5140176) "\n\tpopl %%edi\n\tpopl %%esi\n\tret" : : : "memory");
}
}
void TrafficHornSound::AttachController(void* item) {
    using Descriptor = void* NFS_THISCALL(void*);
    auto* const table = *static_cast<Descriptor***>(item);
    void* const record = table[1](item);
    if ((Field<unsigned>(record) & 0xfff0u) == 0)
        static_cast<volatile TrafficHornSound*>(this)->controller = item;
}
unsigned TrafficHornSound::ControllerMask(unsigned item) { return item != 0 ? ~0u : 0; }
unsigned TrafficHornSound::TruckController() { return ~0u; }
bool TrafficHornSound::HasVoice() const {
    return static_cast<const volatile TrafficHornSound*>(this)->voice != nullptr;
}
void TrafficHornSound::PublishLimit() {
    auto* const fields = static_cast<volatile TrafficHornSound*>(this);
    const bool sounding = fields->voice != nullptr;
    Field<unsigned>(fields->levels, 8) = sounding ? 0x7fffu : 0;
}
void TrafficHornSound::UpdateState(const volatile unsigned& stepCell) {
    auto* const fields = static_cast<volatile TrafficHornSound*>(this);
    void* const firstCar = fields->car;
    if (Field<unsigned char>(firstCar, 0x38) == 0) return;
    fade.Advance(stepCell);
    void* const voice = fields->voice;
    void* const car = fields->car;
    if (voice == nullptr) {
        void* const record = Field<void*>(car, 0x34);
        if (Field<unsigned char>(record, 0x22c) != 0 &&
            Wide(fields->restedAt) + Wide(Global<float>(NFS_AT(sharedFloat3))) <
                Wide(Field<float>(car, 0x3c)) &&
            Wide(fields->nextAttempt) + Wide(Global<float>(NFS_AT(sharedFloat3))) <
                Wide(Field<float>(car, 0x3c)) && fields->allowed != 0) {
            // Reload count before increment, including after every callback path.
            for (int index = 0, count = Global<int>(NFS_AT(data_008EF998));
                 index < count; count = Global<int>(NFS_AT(data_008EF998)), ++index) {
                if (!SlotIsPast(10.0f, index) || Notices(index) == 0) continue;
                void* const world = Global<void*>(NFS_AT(bss_00911FA8));
                const long double roll = shape20::ScaleRandom_4aed10(world, 1.0f);
                if (!(roll < Wide(Global<float>(NFS_AT(rdata_00897E14))))) {
                    const long double held = Global<float>(NFS_AT(bss_00914324));
                    void* const freshCar = fields->car;
                    const long double after = held + Wide(Global<float>(NFS_AT(rdata_00897E08)));
                    if (!(after < Wide(Field<float>(freshCar, 0x3c)))) {
                        Field<unsigned>(this, 0x40) = Field<unsigned>(freshCar, 0x3c);
                        continue;
                    }
                }
                void* const freshCar = fields->car;
                void* const state = Field<void*>(freshCar, 0x34);
                void* const descriptor = Field<void*>(state, 0x208);
                const unsigned horn = Field<unsigned char>(descriptor, 0x4c);
                fields->active = 1;
                StartTimedHonk(this, horn);
            }
        }
    } else if (!(Wide(fields->startedAt) + Wide(fields->duration) >
                    Wide(Field<float>(car, 0x3c)) && fields->active != 0)) {
        if (fields->forced == 0 && fields->fading == 0) EndHonk();
    }
    if (fields->fading != 0 && fields->fade.complete != 0) ReleaseVoice();
}
void TrafficHornSound::UpdateParameters() {
    auto* const fields = static_cast<volatile TrafficHornSound*>(this);
    void* const heldVoice = fields->voice;
    if (heldVoice == nullptr) return;
    void* packed = fields->packedParameters;
    const int pitch = packed != nullptr
        ? PitchMultiplier_4ea620(Field<unsigned>(packed, 8) & 0xffffu) : 0;
    Field<int>(heldVoice, 0xc) = Clamp(pitch, 0x4000);
    packed = fields->packedParameters;
    const int level = packed != nullptr ? Field<unsigned>(packed, 4) & 0x7fffu : 0;
    const int volume = math::IntegerConversion::ToInt32(
        static_cast<long double>(level) * Wide(fields->fade.value));
    void* const volumeVoice = fields->voice;
    Field<int>(volumeVoice, 8) = Clamp(volume, 0x7fff);
    packed = fields->packedParameters;
    int gated = 0;
    if (packed != nullptr) {
        void* const world = Global<void*>(NFS_AT(bss_00911FA8));
        void* const gate = Field<void*>(world, 0x24);
        const int open = Field<int>(gate, 0x24);
        const unsigned word = Field<unsigned>(packed); // Also read when gate is closed.
        if (open != 0) gated = word & 0xffffu;
    }
    void* const gatedVoice = fields->voice;
    Field<int>(gatedVoice, 0x10) = Clamp(gated, 0xffff);
    void* const node = fields->voice;
    void* const inner = Field<void*>(node);
    if (inner != nullptr) Guarded_83179c(inner, static_cast<unsigned char*>(node) + 4);
}
void TrafficHornSound::EmptyUpdate() {}
unsigned TrafficHornSound::TypeInfo(bool truck) {
    return truck ? NFS_AT(data_008EFC3C) : NFS_AT(data_008EFC2C);
}
unsigned TrafficHornSound::TypeName(bool truck) {
    return Global<unsigned>(truck ? NFS_AT(data_008EFC40) : NFS_AT(data_008EFC30));
}
}  // namespace nfs::audio
