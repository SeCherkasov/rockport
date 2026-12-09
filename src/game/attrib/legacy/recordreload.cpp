#include "game/math/scalar/fixed_point16_scale.h"
#include "game/render/scene/scene_view_layout.h"
#include "game/attrib/database/database.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/legacy/cameraanchor.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.


// 0x004713C0 -- the other half of the object 0x004716A0 builds.
//
// game/attrib/legacy/recordconstruct.cpp restores the constructor at 0x004716A0;
// this is the method that swaps the object's attribute collection for a
// different one and then reads the same seven fields out of the new record.
// The two share an object, a record layout and the whole ValueOrDefault
// idiom, and the field list below is the constructor's field list in the
// constructor's order -- +0xCA, +0xCC, +0xD0, +0xD4, +0xD8, +0xE0, +0xDC.
//
// Two things are new here, and both come from the scale word at +0xC4 that
// the constructor leaves at 1.0f:
//
//   +0xCC is divided by it (`fdiv DWORD PTR [esp+0x14]` at 0x0047156B)
//   +0xD8 is multiplied by it (`fld`/`fmul` at 0x004715E5)
//
// and the record is indexed rather than always read at element zero: the
// index is 1 when the global behind 0x006BF530 reads 3 and 0 otherwise
// (`sub`/`neg`/`sbb`/`inc` at 0x004714F4..0x004714FE).
//
// Convention: `this` in ecx (`mov esi,ecx` at 0x004713CA), one stack
// argument (`mov eax,DWORD PTR [esp+0x4]` at 0x004713C0) and `ret 0x4` at
// both exits, 0x00471662 and 0x0047167D -- thiscall. It answers `ebp`,
// which is `this + 0xC8` (`lea` at 0x004713CC, `mov eax,ebp` at 0x0047165E),
// so it is not void.

namespace nfs::attrib {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline unsigned char* Bytes(void* self, unsigned offset) {
    return reinterpret_cast<unsigned char*>(self) + offset;
}

// Native accessors used by the mode-specific reference branch.
using GetSpecFn = void* NFS_THISCALL(void* owner);

// The element the record holds at `index`, or the default for its type when
// the array is shorter than that. The header is eight bytes, so the elements
// start at offset+8; the comparison at 0x00471504 and its six twins is
// unsigned.
inline const void* ElementOrDefault(const unsigned char* record,
                                    unsigned offset, unsigned index,
                                    unsigned stride, int kind) {
    if (index < reinterpret_cast<const Array*>(record + offset)->Count()) {
        return record + offset + 8 + index * stride;
    }
    return DefaultValuePtr(static_cast<unsigned>(kind));
}


// Times 65536 (the constant at 0x00893348), truncated toward zero, divided
// by 360. MSVC spelled the divide with the magic 0xB60B60B7, an add and a
// shift of eight, and the `shr`/`add` behind it is the sign correction that
// makes it truncate toward zero rather than round down.
inline unsigned short ToTurns(long double scaled) {
    return static_cast<unsigned short>(
        ::nfs::math::IntegerConversion::ToInt32(scaled * Global<const float>(::nfs::math::FixedPoint16ScaleAddress())) / 360);
}

// The seven collection references the switch chooses between, in the order
// of the jump table at 0x00471680. Each is a CollectionRef -- class key,
// collection key, cached collection -- and 0x0045A840 turns it into the
// collection it installs in the handle at +0x100.
const unsigned kSpecAccessors[7] = {
    CodeAddress(0x00467d70u),  // key 0x585517F3
    CodeAddress(0x00467df0u),  // key 0xD74C1435
    CodeAddress(0x00467d90u),  // key 0x0C2DA793
    CodeAddress(0x00467dd0u),  // key 0xCCF03CB3
    CodeAddress(0x00467e30u),  // key 0x10204A90
    CodeAddress(0x00467db0u),  // key 0x4B675DC8
    CodeAddress(0x00467e10u),  // key 0xD76A6FAD
};

constexpr unsigned kOwnerAt  = 0xecu;   // the handle the attributes are read from
constexpr unsigned kHandleAt = 0x100u;  // the handle they are installed into
constexpr unsigned kRecordAt = 0x108u;  // that handle's base word

}  // namespace

// The mode word lands at +0xC8 before anything else is decided, and the
// default arm overwrites it with 3 (0x004714A6) -- so a mode above six is
// not merely rejected, it is remapped.
void* NFS_THISCALL CameraAnchor_GetPov(void* self, unsigned mode) {
    auto* const cameraanchor = static_cast<CameraAnchor*>(self);
    cameraanchor->field_c8 = static_cast<unsigned short>(mode);

    if (mode <= 6) {
        void* const spec =
            CodeAt<GetSpecFn>(kSpecAccessors[mode])(Bytes(self, kOwnerAt));
        CollectionHandle::ResolveReference(
            reinterpret_cast<CollectionHandle*>(Bytes(self, kHandleAt)),
            static_cast<CollectionRef*>(spec));
    } else {
        // 0x0047149C. 0xEEC2271A is the default collection key; the class
        // key 0x93C171E4 has no name in this image.
        cameraanchor->field_c8 = 3;
        auto* const handle = reinterpret_cast<CollectionHandle*>(Bytes(self, kHandleAt));
        handle->SetCollection(Database::FindCollection(0x93c171e4u, 0xeec2271au));
    }

    // 0x004714C0. `fcomp` against the zero at 0x00890968 and `test ah,0x41`
    // with `jne`: the branch is taken unless C3 and C0 are both clear, and
    // both are clear only for "greater". Equal, less and unordered all go to
    // the literal 1.0f, which is what `!(value > 0)` says in C++ as well.
    const float stored = cameraanchor->field_c4;
    const float scale =
        stored > Global<const float>(NFS_AT(sharedFloatZero)) ? stored : 1.0f;

    // 0x004714E7. The index is 1 only when the global reads exactly 3.
    const unsigned index = ::nfs::render::SceneViewLayout::RequestedCameraMode() == 3 ? 1u : 0u;

    // The record is fetched again before every field, as the constructor
    // does: 0x00452940 and 0x006269B0 can both move it, and the original
    // asks again for that reason.
    {
        const unsigned char* const record =
            reinterpret_cast<const unsigned char*>(At<unsigned>(self, kRecordAt));
        cameraanchor->field_ca = ToTurns(
            *static_cast<const float*>(ElementOrDefault(record, 0x50, index, 4, 4)));
    }
    {
        const unsigned char* const record =
            reinterpret_cast<const unsigned char*>(At<unsigned>(self, kRecordAt));
        cameraanchor->field_cc =
            *static_cast<const float*>(
                ElementOrDefault(record, 0x20, index, 4, 4)) /
            scale;
    }
    {
        const unsigned char* const record =
            reinterpret_cast<const unsigned char*>(At<unsigned>(self, kRecordAt));
        cameraanchor->field_d0 = *static_cast<const unsigned*>(
            ElementOrDefault(record, 0x40, index, 4, 4));
    }
    {
        const unsigned char* const record =
            reinterpret_cast<const unsigned char*>(At<unsigned>(self, kRecordAt));
        cameraanchor->field_d4 = *static_cast<const unsigned*>(
            ElementOrDefault(record, 0x10, index, 4, 4));
    }
    {
        const unsigned char* const record =
            reinterpret_cast<const unsigned char*>(At<unsigned>(self, kRecordAt));
        cameraanchor->field_d8 = ToTurns(
            static_cast<long double>(scale) *
            *static_cast<const float*>(
                ElementOrDefault(record, 0x30, index, 4, 4)));
    }
    {
        const unsigned char* const record =
            reinterpret_cast<const unsigned char*>(At<unsigned>(self, kRecordAt));
        // The one array of bytes: stride 1 at 0x00471624, and the default
        // asked for is kind 1 rather than kind 4.
        cameraanchor->field_e0 = *static_cast<const unsigned char*>(
            ElementOrDefault(record, 0x64, index, 1, 1));
    }
    {
        const unsigned char* const record =
            reinterpret_cast<const unsigned char*>(At<unsigned>(self, kRecordAt));
        cameraanchor->field_dc = *static_cast<const unsigned*>(
            ElementOrDefault(record, 0x0, index, 4, 4));
    }

    return Bytes(self, 0xc8);
}

}  // namespace nfs::attrib

NFS_BIND_CODE(0x004713c0, nfs::attrib::CameraAnchor_GetPov);
NFS_DIAGNOSTIC_CODE(0x004713c0, nfs::attrib::CameraAnchor_GetPov);
