#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/frontend/garage/state_storage.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/packages/fepackage.h"
#include "game/frontend/widgets/feobject.h"
#include "game/frontend/screens/screen_event_post.h"
#include "game/frontend/garage/vehicle_heat_record.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/main_screen.h"
#include "game/attrib/vehicle/junkman_slot_operations.h"
#include "game/frontend/legacy/feplayercardb.h"
#include "game/frontend/legacy/rideinfo.h"
#include <cstdarg>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/garage/carcustomizemanager.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL Apply_7af330(void* /*self*/, void* part, void* stats);
}  // namespace nfs::attrib
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
int Mode_7a4db0();
void NFS_THISCALL FECustomizationRecord_WriteRideIntoRecord(void* self, void* source);
void NFS_THISCALL MarkPackagesDirty_525a00(void* self);
void NFS_THISCALL Probe_7b18a0(void* self);
void* FieldOfNamed_591e90(const char* name);
void* NFS_THISCALL AppendThenSetField_573960(void* self, void* item);
void* NFS_THISCALL RecordAt_56f120(void* self, unsigned char index);
}  // namespace nfs::frontend



// Bodies of EA library unit 04 that have no file of their own yet.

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


}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007AEF70, 160 bytes. The number a part record stands for. A null
// record, or the flag at 0x0091D3D0 set (0x00575B00), answers zero. With
// the byte at +0x1C set the value comes from the row keyed by +0x18: the
// level read through `self` (0x007A4D40, thiscall, `ret 0x4`) plus +0x14
// minus the maximum level of the instance at self + 8 (0x00672E80),
// looked up by 0x0058ACD0. Otherwise kinds 0x4F..0x52 and 0x85..0x87
// (byte table 0x007AF018 under the switch at 0x007AEFE5) answer zero and
// the rest look the kind at +0x10 up with the record at +0x0C
// (0x0058AD10). Both lookups get the mode of 0x007A4DB0 first and a
// fourth word zero (`add esp,0x10`); only eax of their answer comes
// back. Thiscall, one stack word, `ret 0x4`.
using LevelFn7aef70 = int NFS_THISCALL(void* self, int kind);
using ModeFn7aef70 = int();
using RowFn7aef70 = long long(int mode, unsigned key, int level,
                              int unused);
using RecordFn7aef70 = long long(int mode, unsigned key, void* record,
                                 int unused);

unsigned NFS_THISCALL Value_7aef70(void* self, void* record) {
    if (record == nullptr) {
        return 0;
    }
    if (::nfs::frontend::customization_mode::IsBackRoom() != 0) {
        return 0;
    }
    if (At<unsigned char>(record, 0x1c) != 0) {
        auto* const ccm = static_cast<CarCustomizeManager*>(self);
        const int kind = At<int>(record, 0x18);
        const int most = ::nfs::attrib::JunkmanSlotOperations::ReadMaxLevel(
            &ccm->unk_8, kind);
        const int base = At<int>(record, 0x14);
        const unsigned key = At<unsigned>(record, 0x18);
        const int level =
            ::nfs::CodeAt<LevelFn7aef70>(0x007a4d40u)(self, kind);
        const int sum = level + (base - most);
        const int mode = ::nfs::Named<ModeFn7aef70>(&::nfs::frontend::Mode_7a4db0)();
        return static_cast<unsigned>(
            ::nfs::CodeAt<RowFn7aef70>(0x0058acd0u)(mode, key, sum, 0));
    }
    const unsigned kind = At<unsigned>(record, 0x10);
    if ((kind >= 0x4fu && kind <= 0x52u) ||
        (kind >= 0x85u && kind <= 0x87u)) {
        return 0;
    }
    void* const entry = At<void*>(record, 0xc);
    const int mode = ::nfs::Named<ModeFn7aef70>(&::nfs::frontend::Mode_7a4db0)();
    return static_cast<unsigned>(
        ::nfs::CodeAt<RecordFn7aef70>(0x0058ad10u)(mode, kind, entry, 0));
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
// 0x00739A70 RideInfo::Init -- thiscall, `ret 0x10`.
// 0x005910E0 FEPlayerCarDB::BuildRideForPlayer -- thiscall, `ret 0xc`.
// 0x007594A0 RideInfo::SetStockParts / 0x00739C70.. -- thiscall, bare `ret`.
// 0x0056F2F0 FECustomizationRecord::WriteRideIntoRecord -- thiscall,
// `ret 0x4`.
using WriteRide7af060Fn = void NFS_THISCALL(void* self, void* ride);
// 0x00516B50 cFEng::IsPackagePushed -- thiscall, `ret 0x4`.
using Pushed7af060Fn = bool NFS_THISCALL(void* self, const char* name);
// 0x00591E90 -- cdecl, one stack word: the screen of a package name.
using Screen7af060Fn = void*(const char* name);
}  // namespace

// 0x007AF060, 171 bytes. Builds a stock ride (0x310 bytes) for the player
// car [[this+0x4]] (0x00739A70, 0x005910E0 on [0x0091CF90]+0x10 + 0x414,
// 0x007594A0), writes it into the record +0x1C, copies it to 0x009BA088
// and sets 0x009B9E48; when package 0x0089B2C8 is pushed, hands the copy
// to its screen (0x007A93E0 with 1). thiscall, bare `ret`.
void NFS_THISCALL Rebuild_7af060(void* self) {
    unsigned ride[0xc4];
    ::nfs::frontend::RideInfo::Initialize(
        reinterpret_cast<::nfs::frontend::RideInfo*>(ride), 0xffffffffu, 0, 0, 0);
    ::nfs::frontend::FEPlayerCarDB::BuildRideForPlayer(
        reinterpret_cast<::nfs::frontend::FEPlayerCarDB*>(At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10) + 0x414), *At<unsigned*>(self, 0x4),
        0, ride);
    ::nfs::frontend::RideInfo::ApplyDefaultParts(
        reinterpret_cast<::nfs::frontend::RideInfo*>(ride));
    ::nfs::Named<WriteRide7af060Fn>(&::nfs::frontend::FECustomizationRecord_WriteRideIntoRecord)(
        static_cast<unsigned char*>(self) + 0x1c, ride);
    const char* const package = reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8));
    void* screen = nullptr;
    if (::nfs::Named<Pushed7af060Fn>(&::nfs::frontend::NameExists_516b50)(
            NFS_OBJ(publishedFrontendController), package)) {
        screen = ::nfs::Named<Screen7af060Fn>(&::nfs::frontend::FieldOfNamed_591e90)(package);
    }
    ::nfs::CopyWords(reinterpret_cast<void*>(NFS_AT(bss_009BA088)), ride, 0xc4);
    Global<int>(NFS_AT(bss_009B9E48)) = 1;
    if (screen != nullptr) {
        ::nfs::frontend::GarageMainScreen::SetRideInfo(
            static_cast<::nfs::frontend::GarageMainScreen*>(screen),
            reinterpret_cast<unsigned*>(NFS_AT(bss_009BA088)), 1);
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {// 0x0056F120 FEPlayerCarDB::GetCareerRecordByHandle -- thiscall, `ret 0x4`.
using Career7afb60Fn = void* NFS_THISCALL(void* self, unsigned char handle);
// 0x0056F7B0 -- thiscall, bare `ret`: `fld DWORD PTR [ecx+0xc]`.
// 0x007AF330 -- stdcall, `ret 0x8` (ecx is not read).
using Apply7afb60Fn = void NFS_THISCALL (void* /*self*/, void* part, void* stats);
// 0x007AEEB0 -- thiscall, bare `ret`.

// Career record of the car [this+0x4] (handle byte +0x11) in the player
// car database [0x0091CF90]+0x10 + 0x414.
void* CareerOf7afb60(void* self) {
    return ::nfs::Named<Career7afb60Fn>(&::nfs::frontend::RecordAt_56f120)(
        At<unsigned char*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10) + 0x414,
        At<unsigned char>(At<void*>(self, 0x4), 0x11));
}

// Walks the installed parts ring +0x1B4 (links at +0x4, element = link -
// 4) and applies every enabled one (+0x14) to the stats; with `skip`
// non-null, parts of the same slot (+0x10 of +0xC) are left out.
void ApplyInstalled7afb60(void* self, void* skip, void* stats) {
    unsigned char* const head = static_cast<unsigned char*>(self) + 0x1b4;
    unsigned char* const first = At<unsigned char*>(head, 0x0);
    unsigned char* node = first != nullptr ? first - 4 : nullptr;
    while (node != head - 4) {
        if (skip != nullptr) {
            void* const part = At<void*>(node, 0xc);
            if (At<unsigned>(skip, 0x10) != At<unsigned>(part, 0x10) &&
                At<unsigned char>(node, 0x14) != 0) {
                ::nfs::Named<Apply7afb60Fn>(&::nfs::attrib::Apply_7af330)(nullptr, part, stats);
            }
        } else if (At<unsigned char>(node, 0x14) != 0) {
            ::nfs::Named<Apply7afb60Fn>(&::nfs::attrib::Apply_7af330)(nullptr, At<void*>(node, 0xc),
                                                      stats);
        }
        unsigned char* const next = At<unsigned char*>(node, 0x4);
        node = next != nullptr ? next - 4 : nullptr;
    }
}

// The 0x38-byte stats block: the words from +0x18 on are cleared, the
// rating +0xC comes from the career record.
struct Stats7afb60 {
    unsigned words[0xe];
};
}  // namespace

// 0x007AFC90, 286 bytes. Rating of the car [this+0x4]: while parts are
// pending (0x007AEEB0) and flag bit 0 of [0x0091CF90]+0x12C or the byte
// 0x009B9E8D is set, the record's rating with every enabled installed part
// applied; otherwise the record's own rating. 0x00890DA8 without a career
// record (or a car, on the second path). thiscall, bare `ret`.
long double NFS_THISCALL Rate_7afc90(void* self) {
    auto* const ccm = static_cast<::nfs::frontend::CarCustomizeManager*>(self);
    if (ccm->HasPendingCustomization() &&
        ((At<unsigned char>(NFS_OBJ(bss_0091CF90, .field_00), 0x12c) & 1) != 0 ||
         Global<unsigned char>(NFS_AT(bss_009B9E8D)) != 0)) {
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
        ApplyInstalled7afb60(self, nullptr, &stats);
        return ::nfs::frontend::ReadVehicleHeat(&stats);
    }
    if (ccm->field_4 != nullptr) {
        void* const record = CareerOf7afb60(self);
        if (record != nullptr) {
            return ::nfs::frontend::ReadVehicleHeat(record);
        }
    }
    return NFS_OBJ(earlySharedFloatNegativeOne);
}

}  // namespace nfs::frontend

namespace nfs::frontend {
// 0x007AFFF0, 96 bytes. Attribute key of an option by its index (switch
// through the table 0x007B0050): six fixed hashes; index 5 asks 0x007AFAE0
// on the object 0x009B9EC0 and answers 0x05B1255C when it says yes,
// 0xBB6812BB otherwise (neg/sbb/and/add at 0x007B0034); others 0.
// stdcall, ret 0x4.
using Ask7afff0Fn = unsigned char NFS_THISCALL(void* self);

unsigned NFS_STDCALL KeyOf_7afff0(unsigned index) {
    switch (index) {
    case 0u:
        return 0x05aa9137u;
    case 1u:
        return 0x91997ee8u;
    case 2u:
        return 0x6e101aa7u;
    case 3u:
        return 0x29aa74bau;
    case 4u:
        return 0x9853d9a6u;
    case 5u:
        return ::nfs::CodeAt<Ask7afff0Fn>(0x007afae0u)(
                   reinterpret_cast<void*>(NFS_AT(carCustomizationStorage))) != 0u
                   ? 0x05b1255cu
                   : 0xbb6812bbu;
    case 6u:
        return 0x4ce19aa4u;
    default:
        return 0u;
    }
}

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {// 0x007AADE0 -- thiscall, bare `ret`.
using Plain7ab370Fn = void NFS_THISCALL(void* self);
// 0x00514D10 FEngSetScript -- cdecl, three stack words.
}  // namespace

namespace {
// Element of an intrusive ring whose links sit at +0x4: link - 4, or null.
}  // namespace

// 0x007B0B70, 180 bytes. Clears the enabled byte +0x14 of every element of
// the global ring 0x009BA074 (the end is re-read from 0x009BA078 each
// step), then for every element of the own ring +0x2C starts script
// 0xE6361F46 (enabled, +0x14 of +0x54) or 0x77CDC4E9 on its object +0x4C
// and calls its slot +0xC. thiscall, bare `ret`.

}  // namespace nfs::frontend

namespace nfs::frontend {

}  // namespace nfs::frontend

namespace nfs::frontend {
namespace {// 0x00524850 FEngFindObject -- cdecl, two stack words.
// 0x00514CC0 FEngSetVisible / 0x00514C70 FEngSetInvisible -- cdecl, one
// stack word.
}  // namespace

namespace {// 0x00516C90 cFEng::QueuePackageMessage -- thiscall, `ret 0xc`.
}  // namespace

// 0x007B18F0, 113 bytes. Below 11 in +0x1BC hands over to 0x007B18A0 (a
// tail jump); otherwise sets 0x009B9EB0, dirties the loaded packages
// (0x00525A00 on 0x0091CADC), starts script 0x5079C8F8 on and shows
// object 0xDEE8632B of the package +0x10, calls its own slot +0xC and
// queues 0x8CB81F09 for the package. thiscall, bare `ret`.
void NFS_THISCALL Advance_7b18f0(void* self) {
    if (At<int>(self, 0x1bc) < 0xb) {
        ::nfs::Named<Plain7ab370Fn>(&::nfs::frontend::Probe_7b18a0)(self);
        return;
    }
    NFS_OBJ(bss_009B9EB0) = 1;
    ::nfs::Named<Plain7ab370Fn>(&::nfs::frontend::MarkPackagesDirty_525a00)(NFS_OBJ(publishedFrontendController));
    ::nfs::frontend::FEPackage::SelectCurrentObjectScript(
        static_cast<const char*>(At<void*>(self, 0x10)), 0xdee8632bu, 0x5079c8f8u, 1);
    void* const object = FEPackage::FindCurrentObjectByHash(
        static_cast<const char*>(At<void*>(self, 0x10)), 0xdee8632bu);
    FEObject::ShowTree(reinterpret_cast<FEObject*>(object));
    Slot<Plain7ab370Fn>(self, 0xc)(self);
    ScreenEventQueue::QueueWithDefaultCommand(
        reinterpret_cast<const ScreenPackageStack*>(NFS_OBJ(publishedFrontendController)), 0x8cb81f09u,
        reinterpret_cast<const char*>(static_cast<int>(At<unsigned>(self, 0x10))), 0);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007aef70, nfs::frontend::Value_7aef70);
NFS_DIAGNOSTIC_CODE(0x007aef70, nfs::frontend::Value_7aef70);
NFS_BIND_CODE(0x007af060, nfs::frontend::Rebuild_7af060);
NFS_DIAGNOSTIC_CODE(0x007af060, nfs::frontend::Rebuild_7af060);
NFS_BIND_CODE(0x007afc90, nfs::frontend::Rate_7afc90);
NFS_DIAGNOSTIC_CODE(0x007afc90, nfs::frontend::Rate_7afc90);
NFS_BIND_CODE(0x007afff0, nfs::frontend::KeyOf_7afff0);
NFS_DIAGNOSTIC_CODE(0x007afff0, nfs::frontend::KeyOf_7afff0);
NFS_BIND_CODE(0x007b18f0, nfs::frontend::Advance_7b18f0);
NFS_DIAGNOSTIC_CODE(0x007b18f0, nfs::frontend::Advance_7b18f0);
