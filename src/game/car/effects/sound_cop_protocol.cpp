#include "game/audio/legacy/soundcop.h"
#include "game/car/effects/soundcar.h"
#include "game/stl/algorithms/sortedmap.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "game/car/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
struct __attribute__((may_alias)) BehaviorOwner {
    unsigned unk_00;
    void* volatile bindings;
};
static_assert(offsetof(BehaviorOwner, bindings) == 4);

struct __attribute__((may_alias)) SirenTable {
    unsigned char unk_00[0x34];
    unsigned char NFS_THISCALL (*IsActive)(void*);
    unsigned char unk_38[0x38];
    unsigned NFS_THISCALL (*ReadMode)(void*);
    // Native69469D consumes physical ST0 and rounds only at output+F0.
    long double NFS_THISCALL (*ReadLevel)(void*);
};
static_assert(offsetof(SirenTable, IsActive) == 0x34);
static_assert(offsetof(SirenTable, ReadMode) == 0x70);
static_assert(offsetof(SirenTable, ReadLevel) == 0x74);
struct __attribute__((may_alias)) SirenSource {
    const SirenTable* volatile table;
};
struct __attribute__((may_alias)) HornTable {
    unsigned unk_00;
    unsigned char NFS_THISCALL (*TestFlags)(void*, unsigned);
};
static_assert(offsetof(HornTable, TestFlags) == 4);
struct __attribute__((may_alias)) HornSource {
    const HornTable* volatile table;
};
struct __attribute__((may_alias)) ServiceOutput {
    unsigned char unk_00[0x2c];
    volatile unsigned mode;
    volatile unsigned char sirenActive;
    unsigned char unk_31[0xbf];
    volatile float sirenLevel;
};
static_assert(offsetof(ServiceOutput, mode) == 0x2c);
static_assert(offsetof(ServiceOutput, sirenActive) == 0x30);
static_assert(offsetof(ServiceOutput, sirenLevel) == 0xf0);

void* FindBinding(void* owner, unsigned key) {
    void* const bindings = static_cast<BehaviorOwner*>(owner)->bindings;
    return stl::SortedFindValue8(bindings, key);
}
}  // namespace

void SoundCop::OnBehaviorChanged(const void* message) {
    // Native6A4122 holds EDI before the base callback, independent of S+4.
    asm volatile("" : "+r"(message) :: "memory");
    car::SoundCar::BehaviorChangedEntry(this, message);
    unsigned id = *static_cast<const volatile unsigned*>(message);
    asm volatile("" : "+r"(id) :: "memory");
    const unsigned sirenId = *reinterpret_cast<const volatile unsigned*>(
        NFS_AT(bss_0092C5F0, 0));
    if (id == sirenId) {
        sirenSource = FindBinding(behaviorOwner, CodeAddress(0x4038e0));
    } else {
        const unsigned hornId = *reinterpret_cast<const volatile unsigned*>(
            NFS_AT(bss_0092C618, 0));
        if (id == hornId) {
            hornSource = FindBinding(behaviorOwner, CodeAddress(0x620fd0));
        }
    }
}
void NFS_THISCALL SoundCop::BehaviorChangedEntry(void* self, const void* message) {
    static_cast<SoundCop*>(self)->OnBehaviorChanged(message);
}

void SoundCop::OnService(void* output) {
    // Native694662 holds EDI before Service694160; its caller word may change.
    asm volatile("" : "+r"(output) :: "memory");
    car::SoundCar::ServiceEntry(this, output);
    auto* const record = static_cast<ServiceOutput*>(output);
    void* const initialSiren = sirenSource;
    if (initialSiren != nullptr) {
        const auto* table = static_cast<SirenSource*>(initialSiren)->table;
        record->mode = table->ReadMode(initialSiren);
        // Each callback may replace the source: native reloads +98 twice.
        void* const activeSiren = sirenSource;
        table = static_cast<SirenSource*>(activeSiren)->table;
        if (table->IsActive(activeSiren) != 0) {
            record->sirenActive = 1;
        }
        void* const levelSiren = sirenSource;
        table = static_cast<SirenSource*>(levelSiren)->table;
        record->sirenLevel = static_cast<float>(table->ReadLevel(levelSiren));
    }
    void* const horn = hornSource;
    if (horn != nullptr) {
        const auto* const table = static_cast<HornSource*>(horn)->table;
        if (table->TestFlags(horn, 0x7000) != 0) {
            record->mode = 3;
        }
    }
}
void NFS_THISCALL SoundCop::ServiceEntry(void* self, void* output) {
    static_cast<SoundCop*>(self)->OnService(output);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x006a4120, nfs::audio::SoundCop::BehaviorChangedEntry);
NFS_DIAGNOSTIC_CODE(0x006a4120, nfs::audio::SoundCop::BehaviorChangedEntry);
NFS_BIND_CODE(0x00694660, nfs::audio::SoundCop::ServiceEntry);
NFS_DIAGNOSTIC_CODE(0x00694660, nfs::audio::SoundCop::ServiceEntry);
