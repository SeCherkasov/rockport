#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/frontend/legacy/class_008b751c.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL Apply_7af330(void* /*self*/, void* part, void* stats);
}  // namespace nfs::attrib
namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56f120(void* self, unsigned char index);
}  // namespace nfs::frontend
namespace nfs::sweep13 {
void* NFS_THISCALL Lookup_7a4b80(void* self, unsigned key);
}  // namespace nfs::sweep13



// RateWith, EA library unit 04.

namespace nfs::frontend {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

namespace {// 0x0056F120 FEPlayerCarDB::GetCareerRecordByHandle -- thiscall, `ret 0x4`.
using Career7afb60Fn = void* NFS_THISCALL(void* self, unsigned char handle);
// 0x0056F7B0 -- thiscall, bare `ret`: `fld DWORD PTR [ecx+0xc]`.
// 0x007A4B80 -- thiscall, `ret 0x4`.
using Lookup7afb60Fn = void* NFS_THISCALL(void* self, unsigned key);
// 0x007AF330 -- stdcall, `ret 0x8` (ecx is not read).
using Apply7afb60Fn = void NFS_THISCALL (void* /*self*/, void* part, void* stats);

// Career record of the car [this+0x4] (handle byte +0x11) in the player
// car database [0x0091CF90]+0x10 + 0x414.
void* CareerOf7afb60(void* self) {
    return ::nfs::Named<Career7afb60Fn>(&::nfs::frontend::RecordAt_56f120)(
        At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10) + 0x414,
        At<unsigned char>(static_cast<CarCustomizeManager*>(self)->field_4, 0x11));
}

// Walks the installed parts ring +0x1B4 (links at +0x4, element = link -
// 4) and applies every enabled one (+0x14) to the stats; with `skip`
// non-null, parts of the same slot (+0x10 of +0xC) are left out.
void ApplyInstalled7afb60(void* self, void* skip, void* stats) {
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x1b4;
    unsigned char* const first = static_cast<unsigned char*>(static_cast<CarCustomizeManager*>(self)->field_1b4);
    unsigned char* node = first != nullptr ? first - 4 : nullptr;
    while (node != head - 4) {
        if (skip != nullptr) {
            void* const part = reinterpret_cast<Class_008B751C*>(node)->field_c;
            if (At<unsigned>(skip, 0x10) != At<unsigned>(part, 0x10) &&
                reinterpret_cast<Class_008B751C*>(node)->field_14 != 0) {
                ::nfs::Named<Apply7afb60Fn>(&::nfs::attrib::Apply_7af330)(nullptr, part, stats);
            }
        } else if (reinterpret_cast<Class_008B751C*>(node)->field_14 != 0) {
            ::nfs::Named<Apply7afb60Fn>(&::nfs::attrib::Apply_7af330)(nullptr, reinterpret_cast<Class_008B751C*>(node)->field_c,
                                                      stats);
        }
        unsigned char* const next = static_cast<unsigned char*>(reinterpret_cast<Class_008B751C*>(node)->field_4);
        node = next != nullptr ? next - 4 : nullptr;
    }
}

// The 0x38-byte stats block: the words from +0x18 on are cleared, the
// rating +0xC comes from the career record.
struct Stats7afb60 {
    unsigned words[0xe];
};
}  // namespace

// 0x007AFB60, 291 bytes. Rating of the car [this+0x4] with part `skip`
// swapped in: 0.0 (0x00890968) without a car, 0x00890DA8 without a career
// record; else a stats block seeded with the record's rating, `skip`
// applied when its slot's installed part (0x007A4B80 of +0x10) differs from
// its own (+0xC), then every enabled installed part of another slot; the
// answer is the block's rating, left wide. thiscall, `ret 0x4`.
long double NFS_THISCALL RateWith_7afb60(void* self, void* skip) {
    auto* const ccm = static_cast<::nfs::frontend::CarCustomizeManager*>(self);
    if (ccm->field_4 == nullptr) {
        return NFS_OBJ(sharedFloatZero);
    }
    Stats7afb60 stats;
    for (unsigned i = 6; i < 0xe; ++i) {
        stats.words[i] = 0;
    }
    void* const record = CareerOf7afb60(self);
    if (record == nullptr) {
        return NFS_OBJ(earlySharedFloatNegativeOne);
    }
    const float rating =
        ::nfs::frontend::ReadVehicleHeat(record);
    stats.words[3] = __builtin_bit_cast(unsigned, rating);
    if (skip != nullptr &&
        At<void*>(skip, 0xc) != ::nfs::Named<Lookup7afb60Fn>(&::nfs::sweep13::Lookup_7a4b80)(
                                    self, At<unsigned>(skip, 0x10))) {
        ::nfs::Named<Apply7afb60Fn>(&::nfs::attrib::Apply_7af330)(nullptr, skip, &stats);
    }
    ApplyInstalled7afb60(self, skip, &stats);
    return ::nfs::frontend::ReadVehicleHeat(&stats);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007afb60, nfs::frontend::RateWith_7afb60);
NFS_DIAGNOSTIC_CODE(0x007afb60, nfs::frontend::RateWith_7afb60);
