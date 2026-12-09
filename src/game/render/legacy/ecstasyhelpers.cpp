#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/file/archives/sorted_record_table.h"
#include "game/math/scalar/integer_conversion.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/render/scene/scene_view.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void* DefaultValuePtr(unsigned);
}  // namespace nfs::attrib
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str



// Bodies of zEcstasy.obj that have no file of their own yet.

namespace nfs::render {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

}  // namespace nfs::render

namespace nfs::render {
// 0x004FA150, 72 bytes. Constructor of a vector: the three words +0x4,
// +0x8, +0xC cleared, then 0x004F9E40 (thiscall, `ret 0x4`) reserves
// 0x80 elements. Answers `this`. The MSVC exception frame only unwinds
// and is not reproduced. thiscall, bare `ret`.
using Construct4fa150ReserveFn = void NFS_THISCALL(void* self,
                                                   unsigned count);

void* NFS_THISCALL Construct_4fa150(void* self) {
    At<unsigned>(self, 0x4) = 0u;
    At<unsigned>(self, 0x8) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    ::nfs::CodeAt<Construct4fa150ReserveFn>(0x004f9e40u)(self, 0x80u);
    return self;
}

}  // namespace nfs::render

namespace nfs::render {
// 0x00460C70, bStrCpy: cdecl (dst, src).
using Copy4fb9a0Fn = char*(char* dst, const char* src);
// 0x00460BF0, bStringHash: cdecl.
using Hash4fb9a0Fn = unsigned(const char* text);

// 0x004FB9A0, 38 bytes. Copies `name` to +0xA0 and stores its hash at
// +0x10. Thiscall, `ret 0x4`.
void NFS_THISCALL SetName_4fb9a0(void* self, const char* name) {
    unsigned char* const base = static_cast<unsigned char*>(self);
    ::nfs::CodeAt<Copy4fb9a0Fn>(0x00460c70u)(
        reinterpret_cast<char*>(base + 0xa0), name);
    *reinterpret_cast<unsigned*>(base + 0x10) =
        ::nfs::Named<Hash4fb9a0Fn>(&::nfs::str::Hash)(name);
}

}  // namespace nfs::render

namespace nfs::render {
// 0x004FBF40, 35 bytes. Looks `key` up among the [+0xC] eight-byte records
// at [+0x74] of `table`; a null table answers null (the argument itself in
// eax). Cdecl, bare `ret`.
void* Find_4fbf40(void* table, unsigned key) {
    if (table == nullptr) {
        return nullptr;
    }
    return ::nfs::file::SortedRecordTable::FindFirst(
        key, At<void*>(table, 0x74u), At<int>(table, 0xcu), 0u, 8u);
}

}  // namespace nfs::render

namespace nfs::render {
namespace {


}  // namespace

// 0x004FCA80, 50 bytes. When amount * [0x008933D4] is below `limit`
// (mask 0x5 with `jp` at 0x004FCA96: unordered goes with "not below"),
// scales +0xC by amount / limit; otherwise doubles +0xC (`fadd st,st`).
// Both wide values are truncated through _ftol. Thiscall, `ret 0x8`.
int NFS_THISCALL Scale_4fca80(void* self, float amount, float limit) {
    const long double scaled =
        static_cast<long double>(amount) *
        *reinterpret_cast<const float*>(NFS_AT(sharedGeneralHalf));
    const long double base =
        static_cast<::nfs::render::SceneView*>(self)->projectionScale;
    if (scaled < limit) {
        return ::nfs::math::IntegerConversion::ToInt32(base / limit * amount);
    }
    return ::nfs::math::IntegerConversion::ToInt32(base + base);
}

}  // namespace nfs::render

namespace nfs::render {
// 0x00452940, Attrib::Private::GetLength: thiscall, bare `ret`.
using Length4fd6c0Fn = unsigned NFS_THISCALL(void* array);
// 0x006269B0, Attrib::DefaultDataArea: cdecl (size).
using Default4fd6c0Fn = void*(unsigned size);

// 0x004FD6C0, 44 bytes. The twelve-byte element `index` of the Attrib
// array stored at +0x8 (items from +0x8 of the array), or a default data
// area of 0xC bytes when the index is out of range (unsigned `jae`).
// Thiscall, `ret 0x4`.
void* NFS_THISCALL Element_4fd6c0(void* self, unsigned index) {
    unsigned char* const array =
        *reinterpret_cast<unsigned char**>(static_cast<unsigned char*>(self) +
                                           0x8);
    if (index < ::nfs::CodeAt<Length4fd6c0Fn>(0x00452940u)(array)) {
        return array + index * 12u + 0x8;
    }
    return ::nfs::Named<Default4fd6c0Fn>(&::nfs::attrib::DefaultValuePtr)(0xcu);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004fa150, nfs::render::Construct_4fa150);
NFS_DIAGNOSTIC_CODE(0x004fa150, nfs::render::Construct_4fa150);
NFS_BIND_CODE(0x004fb9a0, nfs::render::SetName_4fb9a0);
NFS_DIAGNOSTIC_CODE(0x004fb9a0, nfs::render::SetName_4fb9a0);
NFS_BIND_CODE(0x004fbf40, nfs::render::Find_4fbf40);
NFS_DIAGNOSTIC_CODE(0x004fbf40, nfs::render::Find_4fbf40);
NFS_BIND_CODE(0x004fca80, nfs::render::Scale_4fca80);
NFS_DIAGNOSTIC_CODE(0x004fca80, nfs::render::Scale_4fca80);
NFS_BIND_CODE(0x004fd6c0, nfs::render::Element_4fd6c0);
NFS_DIAGNOSTIC_CODE(0x004fd6c0, nfs::render::Element_4fd6c0);
