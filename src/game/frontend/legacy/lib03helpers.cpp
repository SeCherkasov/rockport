#include "game/world/original_data/world_object_slots.h"
#include "game/frontend/engine/frontend_controller_slot.h"
#include "game/frontend/garage/customization_mode.h"
#include "game/frontend/garage/garage_car_preview.h"
#include "game/frontend/garage/car_render_record_index.h"
#include "game/race/parameters/race_parameters.h"
#include "game/world/streaming/carloader.h"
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
namespace nfs::frontend {
bool NFS_THISCALL NameExists_516b50(void* self, const char* name);
void PublishField_515c00(void* field, unsigned value);
void* FieldOfNamed_591e90(const char* name);
}  // namespace nfs::frontend
namespace nfs::race {
}  // namespace nfs::race
namespace nfs::str {
int FormatIgnoringSize(char* destination, int , const char* format, ...);
unsigned HashUpperUnsigned(const char* text);
}  // namespace nfs::str



// Bodies of EA library unit 03 that have no file of their own yet.

namespace nfs::frontend {
void* NFS_THISCALL RecordAt_56f100(void* self, unsigned char index);
}  // namespace nfs::frontend

namespace nfs::frontend {
void* NFS_THISCALL ElementForIndex_56f250(void* self, unsigned, unsigned index);
}  // namespace nfs::frontend

namespace nfs::sweep13 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned char*>(self) + offset);
}

void* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<unsigned char*>(self) + offset;
}

}  // namespace

// 0x007A4B80. Member-function twin of 0x007AED20's miss path: no registry
// lookup here, straight into the same three-call tail, keyed by the
// object's own +0x4 field instead of the fixed global 0x009B9EC4, and
// indexed by the function's own stack argument instead of a separately
// looked-up global.
void* NFS_THISCALL Lookup_7a4b80(void* self, unsigned key) {
    auto* const obj = static_cast<::nfs::frontend::CarCustomizeManager*>(self);
    void* const table = At<void*>(NFS_OBJ(bss_0091CF90, .field_00), 0x10u);
    void* const handle_owner = obj->field_4;
    unsigned char const flag = At<unsigned char>(handle_owner, 0x10u);
    void* const record = frontend::RecordAt_56f100(Bytes(table, 0x414u), flag);
    const unsigned record_index = frontend::FindCarRenderRecordIndex(handle_owner);
    return frontend::ElementForIndex_56f250(record, record_index, key);
}

}  // namespace nfs::sweep13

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

// 0x007A4DB0, 55 bytes. Mode number from the flags +0x12C of the settings
// at 0x0091CF90: with bit 0 set, 10 when the byte 0x00575B00 answers is
// set and 2 otherwise (neg/sbb/and/add at 0x007A4DC3); else 4 when bits 3
// and 5 are both set and 1 otherwise. cdecl, ret.

int Mode_7a4db0() {
    void* const settings = NFS_OBJ(bss_0091CF90, .field_00);
    if ((At<unsigned char>(settings, 0x12c) & 1u) != 0u) {
        return ::nfs::frontend::customization_mode::IsBackRoom() != 0u ? 10 : 2;
    }
    const unsigned flags = At<unsigned>(settings, 0x12c);
    if ((flags & 0x8u) != 0u && (flags & 0x20u) != 0u) {
        return 4;
    }
    return 1;
}

}  // namespace nfs::frontend


namespace nfs::frontend {
// 0x007A9E10, 75 bytes. With the package 0x0089B2C8 pushed (0x00516B50,
// thiscall on 0x0091CADC) its field record (0x00591E90, cdecl) gets 1 at
// +0x54 -- without it the original writes through 0 all the same -- and,
// when the car at +0x2C has its flag +0x620 set, its +0x624 is unloaded
// (CarLoader::Unload 0x0075BAD0, thiscall on 0x009B2C00). Cdecl, `ret`.
using Pushed7a9e10Fn = bool NFS_THISCALL(void* fe, const char* name);
using Field7a9e10Fn = void*(const char* name);

void Release_7a9e10() {
    const char* const name = reinterpret_cast<const char*>(NFS_AT(rdata_0089B2C8));
    void* record = ::nfs::Opaque<void*>(nullptr);
    if (::nfs::Named<Pushed7a9e10Fn>(&::nfs::frontend::NameExists_516b50)(NFS_OBJ(publishedFrontendController),
                                            name)) {
        record = ::nfs::Named<Field7a9e10Fn>(&::nfs::frontend::FieldOfNamed_591e90)(name);
    }
    At<unsigned>(record, 0x54) = 1u;
    void* const car = At<void*>(record, 0x2c);
    if (At<unsigned char>(car, 0x620) != 0) {
        ::nfs::world::CarLoader::ReleaseRideByKey(
            reinterpret_cast<::nfs::world::CarLoader*>(NFS_AT(carLoaderStorage)), At<int>(car, 0x624));
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a4b80, nfs::sweep13::Lookup_7a4b80);
NFS_DIAGNOSTIC_CODE(0x007a4b80, nfs::sweep13::Lookup_7a4b80);
NFS_BIND_CODE(0x007a4db0, nfs::frontend::Mode_7a4db0);
NFS_DIAGNOSTIC_CODE(0x007a4db0, nfs::frontend::Mode_7a4db0);
NFS_BIND_CODE(0x007a9e10, nfs::frontend::Release_7a9e10);
NFS_DIAGNOSTIC_CODE(0x007a9e10, nfs::frontend::Release_7a9e10);
