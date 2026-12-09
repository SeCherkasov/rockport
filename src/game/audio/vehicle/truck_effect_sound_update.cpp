#if defined(__x86_64__)
#include "game/audio/vehicle/truck_effect_sound.h"
namespace nfs::audio { void TruckEffectSound::Update() { UpdateTruckEffectSound(*this); } void TruckEffectSound::Publish() { PublishTruckEffectSound(*this); } void TruckEffectSound::Stop() { StopTruckEffectSound(*this); } }
#else
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/vehicle/truck_effect_sound.h"
#include "core/original.h"
#include "core/x87.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
template<class T> volatile T& Field(void* object, unsigned offset = 0) {
    return *reinterpret_cast<volatile T*>(static_cast<unsigned char*>(object) + offset);
}
const volatile float& Constant(unsigned address) { return *reinterpret_cast<volatile float*>(address); }
unsigned short CompareFloat(const volatile float& value, const volatile float& limit) {
    unsigned short status;
    asm volatile("flds %1\n\tfcomps %2\n\tfnstsw %%ax" : "=a"(status)
        : "m"(value), "m"(limit) : "memory", "st");
    return status;
}
unsigned short CompareWide(long double value, const volatile float& limit) {
    unsigned short status;
    asm volatile("fldt %1\n\tfcomps %2\n\tfnstsw %%ax" : "=a"(status)
        : "m"(value), "m"(limit) : "memory", "st");
    return status;
}
void* CurrentState(TruckEffectSound* sound) {
    void* const source = static_cast<volatile TruckEffectSound*>(sound)->source;
    return Field<void*>(source, 0x34);
}
using SetName = void NFS_THISCALL(void*, const char*);
void NameRecord(const char* name) {
    void* const world = *reinterpret_cast<void* volatile*>(NFS_AT(bss_00911FA8));
    CodeAt<SetName>(0x004ae980u)(world, name);
}
int SubtractPitchBase(int value) {
    const unsigned bits = static_cast<unsigned>(value) - 0x1000u;
    int result;
    __builtin_memcpy(&result, &bits, sizeof(result));
    return result;
}
}

long double TruckEffectSound::ForwardSpan(void* state) {
    // Native loads z, y, x, then evaluates (x*x + y*y) + z*z at x87 width.
    const long double z = Field<float>(state, 0x58);
    const long double y = Field<float>(state, 0x54);
    const long double x = Field<float>(state, 0x50);
    const long double xy = x * x + y * y;
    const long double squared = xy + z * z;
    return SquareRoot(squared) * Constant(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
}
long double TruckEffectSound::SidewaysSpan(void* state) {
    const long double z = Field<float>(state, 0x58);
    const long double y = Field<float>(state, 0x54);
    const long double x = Field<float>(state, 0x50);
    const long double yz = y * y + z * z;
    const long double squared = yz + x * x;
    return SquareRoot(squared) * Constant(NFS_AT(sharedMilesPerHourPerMetrePerSecond));
}
bool TruckEffectSound::SelectRecord() {
    auto* const fields = static_cast<volatile TruckEffectSound*>(this);
    if (fields->record != nullptr) return true;
    void* const state = CurrentState(this);
    TruckEffectRecord* made;
    if (Field<unsigned>(state, 0x1ec) != 0) {
        const unsigned seed = CodeAt<unsigned(int)>(0x0045da30u)(4) + 2u;
        NameRecord(reinterpret_cast<const char*>(NFS_AT(rdata_008991E4)));
        made = BuildRecord(seed, 0);
        fields->record = made;
        if (made == nullptr) return false;
        void* const inner = static_cast<volatile TruckEffectRecord*>(made)->inner;
        int answer = 0;
        if (inner == nullptr) return false;
        MessageBankNodeLists::ReadReferenceCount(inner, &answer);
        return answer >= 3;
    }

    // All four comparisons reject unordered, just like native masks 41/05/01.
    if ((CompareFloat(Field<float>(state, 0x80), Constant(NFS_AT(sharedGeneralHalf))) & 0x4100) != 0 &&
        (CompareFloat(Field<float>(state, 0xa0), Constant(NFS_AT(sharedFloatZero))) & 0x4100) != 0)
        return true;
    const long double span = ForwardSpan(state);
    if ((CompareWide(span, Constant(NFS_AT(sharedUnitAndBaseInterface))) & 0x0500) != 0x0100) return true;
    if ((CompareFloat(fields->previousSpan, Constant(NFS_AT(sharedUnitAndBaseInterface))) & 0x0100) != 0)
        return true;
    if (fields->brakeLatch != 0) return true;

    const unsigned seed = CodeAt<unsigned(int)>(0x0045da30u)(2);
    NameRecord(reinterpret_cast<const char*>(NFS_AT(rdata_008991CC)));
    made = BuildRecord(seed, 1);
    fields->record = made;
    if (made == nullptr) return false;
    if (CodeAt<int NFS_THISCALL(void*)>(0x004d5550u)(made) < 3) return false;
    fields->brakeLatch = 1;
    return true;
}
void TruckEffectSound::Update() {
    auto* const fields = static_cast<volatile TruckEffectSound*>(this);
    if (!SelectRecord()) {
        // Ask/Count may have replaced the published pointer: release the fresh one.
        Stop();
        return;
    }
    if (fields->brakeLatch != 0) {
        const long double span = SidewaysSpan(CurrentState(this));
        if ((CompareWide(span, fields->previousSpan) & 0x4100) == 0) fields->brakeLatch = 0;
    }
    // Native reloads source/state for this second evaluation.
    const long double span = ForwardSpan(CurrentState(this));
    // 4F154D is the single binary32 narrowing, not a retained wide C++ value.
    asm volatile("fldt %1\n\tfstps %0" : "=m"(fields->previousSpan)
        : "m"(span) : "memory", "st");
}
void TruckEffectSound::Publish() {
    auto* const fields = static_cast<volatile TruckEffectSound*>(this);
    TruckEffectRecord* const initial = fields->record;
    if (initial == nullptr) return;
    void* const inner = static_cast<volatile TruckEffectRecord*>(initial)->inner;
    int state = 0;
    if (inner != nullptr) {
        MessageBankNodeLists::ReadReferenceCount(inner, &state);
        if (state == 1) {
            Stop();
            return;
        }
    }

    void* levels = fields->levels;
    int value = levels != nullptr ? static_cast<int>((Field<unsigned>(levels) >> 16) & 0x7fffu) : 0;
    TruckEffectRecord* target = fields->record;
    static_cast<volatile TruckEffectRecord*>(target)->volume = Clamp(value, 0, 0x7fff);

    levels = fields->levels;
    value = GatedLowHalf(levels);
    target = fields->record;
    static_cast<volatile TruckEffectRecord*>(target)->pitch = Clamp(value, 0, 0xffff);

    levels = fields->levels;
    value = levels != nullptr ? CodeAt<int(int)>(0x004ea620u)(
        static_cast<int>(Field<unsigned>(levels, 4) & 0xffffu)) : 0;
    target = fields->record;  // Fresh after the pitch-mapper callback.
    value = SubtractPitchBase(value);
    static_cast<volatile TruckEffectRecord*>(target)->offset = Clamp(value, -0x3fff, 0x3fff);

    TruckEffectRecord* const held = fields->record;
    void* const object = static_cast<volatile TruckEffectRecord*>(held)->inner;
    if (object != nullptr) CodeAt<int NFS_THISCALL(void*, void*)>(0x0083179cu)(
        object, reinterpret_cast<unsigned char*>(held) + 4);
}
}  // namespace nfs::audio

#endif
