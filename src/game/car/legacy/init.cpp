#include "game/car/original_data/car_resource_slots.h"
#include "game/attrib/database/attribute_entries.h"
#include "game/math/transforms/identity_transform.h"
#include "game/sim/world.h"
#include "game/car/physics/collision_geometry.h"
#include "game/car/render/car_render_record_catalog.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* NFS_THISCALL SortedFindValue8(void* self, unsigned key);
}  // namespace nfs::stl
namespace nfs::str {
unsigned Hash(const char* text);
}  // namespace nfs::str
namespace nfs::sweep21 {
}  // namespace nfs::sweep21
namespace nfs::sweep23 {
void NFS_THISCALL BuildTransform_667ff0(void* self, void* out);
}  // namespace nfs::sweep23



// Collide, Extra, Init, Matrix and others, zPhysics.obj.

namespace nfs::car {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

namespace {

// 0x00460BF0 bStringHash -- cdecl, one word.
using Hash669080Fn = unsigned(const char* text);
// The catalog returns index 0x54 when no name matches.
// 0x006E8DF0 Sim::GetUserMode -- cdecl, nothing on the stack.
using UserMode669080Fn = unsigned ();

}  // namespace

// 0x00669080, 147 bytes. Fill a car-cost record from a named entry: index
// by the name's hash (empty text when the name is null), then for a valid
// index below 0x54 the skinned flag (4), the resource cost at +0x4, the
// caller's flag (2) and a non-zero cost (1). thiscall, `ret 0xc`; answers
// the record. The flag is the second stack word (0x006690F3 reads E+8) and
// the cost's kind the third (0x006690D6 reads E+0xC).
void* NFS_THISCALL Init_669080(void* self, void* entry, bool flag,
                               int kind) {
    At<unsigned>(self, 0x8) = 0u;
    const char* name = At<const char*>(At<void*>(entry, 0x8), 0x1C);
    if (name == nullptr) {
        name = reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }
    const int index = CarRenderRecordCatalog::FindIndex(
        reinterpret_cast<void*>(NFS_AT(carPartTableCatalog)),
        ::nfs::Named<Hash669080Fn>(&::nfs::str::Hash)(name));
    At<int>(self, 0x0) = index;
    if (index == -1 || index >= 0x54) {
        return self;
    }
    if (CarRenderRecordCatalog::IsSkinned(index) != 0) {
        At<unsigned>(self, 0x8) |= 4u;
    }
    const bool single = ::nfs::sim::SimulationWorld::UserMode() == 1;
    // Native consumes the low byte of the second word; the third was unused.
    (void)single;
    const int cost = CarRenderRecordCatalog::ResourceCost(
        At<int>(self, 0x0), static_cast<unsigned char>(kind));
    At<int>(self, 0x4) = cost;
    if (flag) {
        At<unsigned>(self, 0x8) |= 2u;
    }
    if (cost != 0) {
        At<unsigned>(self, 0x8) |= 1u;
    }
    return self;
}

}  // namespace nfs::car

namespace nfs::car {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

namespace {

// Slot 0x2C of the member at +0x34 -- thiscall, nothing: answers a byte.
using Held66af60Fn = unsigned char NFS_THISCALL(void* self);

}  // namespace

// 0x0066AF60, 126 bytes. Count a timer at +0xD4 down: nothing while it is
// not above zero; while held (slot 0x2C of +0x34) it is reloaded from
// attribute 0xC141F7F8; otherwise it drops by the step, and the wide
// difference below zero clears it and answers true. The rounded value is
// stored before that test. thiscall, `ret 0x4`.
bool NFS_THISCALL Tick_66af60(void* self, float step) {
    if (!(At<float>(self, 0xD4) > NFS_OBJ(sharedFloatZero))) {
        return false;
    }
    void* const member = static_cast<unsigned char*>(self) + 0x34;
    if (Slot<Held66af60Fn>(member, 0x2C)(member) != 0) {
        const unsigned* value = static_cast<const unsigned*>(::nfs::attrib::GetValuePtr(
            static_cast<unsigned char*>(self) + 0xA4, 0xC141F7F8u, 0u));
        if (value == nullptr) {
            value = static_cast<const unsigned*>(::nfs::attrib::DefaultValuePtr(4u));
        }
        At<unsigned>(self, 0xD4) = *value;
        return false;
    }
    const long double left =
        static_cast<long double>(At<float>(self, 0xD4)) - step;
    ::nfs::StoreWord<float>(self, 0xD4, static_cast<float>(left));
    if (!(left < NFS_OBJ(sharedFloatZero))) {
        return false;
    }
    At<unsigned>(self, 0xD4) = 0u;
    return true;
}

}  // namespace nfs::car

namespace nfs::car {
namespace {

// Slot 0x4 of the member at +0xB0 -- thiscall, one word: fills a matrix,
// answers a byte.
using Fill66b4a0Fn = unsigned char NFS_THISCALL(void* self, void* matrix);
// Own slot 0x20 -- thiscall, nothing: the attached object.
using Attached66b4a0Fn = void* NFS_THISCALL(void* self);
// Slot 0x64 of that object -- thiscall, one word.
using Matrix66b4a0Fn = void NFS_THISCALL(void* self, void* matrix);

}  // namespace

// 0x0066B4A0, 120 bytes. Matrix of an object: with the flag at +0xB8 the
// member at +0xB0 fills it, the identity when that fails; otherwise the
// attached object's slot 0x64, then the body at +0x9C (0x667FF0), then
// the identity. thiscall, `ret 0x4`.
void NFS_THISCALL Matrix_66b4a0(void* self, void* matrix) {
    if (At<unsigned char>(self, 0xB8) != 0) {
        void* const member = static_cast<unsigned char*>(self) + 0xB0;
        if (Slot<Fill66b4a0Fn>(member, 0x4)(member, matrix) != 0) {
            return;
        }
        ::nfs::CopyWords(matrix, ::nfs::math::IdentityTransform(),
                         0x10u);
        return;
    }
    if (Slot<Attached66b4a0Fn>(self, 0x20)(self) != nullptr) {
        void* const attached = Slot<Attached66b4a0Fn>(self, 0x20)(self);
        Slot<Matrix66b4a0Fn>(attached, 0x64)(attached, matrix);
        return;
    }
    void* const body = At<void*>(self, 0x9C);
    if (body != nullptr) {
        ::nfs::Named<Matrix66b4a0Fn>(&::nfs::sweep23::BuildTransform_667ff0)(body, matrix);
        return;
    }
    ::nfs::CopyWords(matrix, ::nfs::math::IdentityTransform(),
                     0x10u);
}

}  // namespace nfs::car

namespace nfs::car {
namespace {// 0x0045A430 Attrib::Instance::~Instance -- thiscall, bare `ret`.

}  // namespace

namespace {

// 0x004AB2C0 Attrib::Gen::engine::engine and 0x004AB5D0 (the same shape
// for another class) -- thiscall, `ret 0xc`.
using Bind66c4c0Fn = void* NFS_THISCALL(void* self, const void* key,
                                        unsigned second, void* third);

}  // namespace

// 0x0066C8A0, 123 bytes. Entries past the first two in an instance's
// array attribute 0x07A7A3E5 (12 default bytes): the bound layout's
// length minus two, zero when it is two or less. cdecl, one word; the EH
// frame only guards the instance.
unsigned Extra_66c8a0(void* instance) {
    const unsigned* key = static_cast<const unsigned*>(::nfs::attrib::GetValuePtr(
        instance, 0x07A7A3E5u, 0u));
    if (key == nullptr) {
        key = static_cast<const unsigned*>(::nfs::attrib::DefaultValuePtr(0xCu));
    }
    alignas(4) unsigned char record[0x14];
    void* const bound =
        ::nfs::CodeAt<Bind66c4c0Fn>(0x004AB5D0u)(record, key, 0u, nullptr);
    const unsigned length = ::nfs::attrib::ArrayGetCount(
        reinterpret_cast<const ::nfs::attrib::Array*>(At<void*>(bound, 0x8)));
    unsigned extra = 0u;
    if (length > 2u) {
        extra = length - 2u;
    }
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(record));
    return extra;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x00669080, nfs::car::Init_669080);
NFS_DIAGNOSTIC_CODE(0x00669080, nfs::car::Init_669080);
NFS_BIND_CODE(0x0066af60, nfs::car::Tick_66af60);
NFS_DIAGNOSTIC_CODE(0x0066af60, nfs::car::Tick_66af60);
NFS_BIND_CODE(0x0066b4a0, nfs::car::Matrix_66b4a0);
NFS_DIAGNOSTIC_CODE(0x0066b4a0, nfs::car::Matrix_66b4a0);
NFS_BIND_CODE(0x0066c8a0, nfs::car::Extra_66c8a0);
NFS_DIAGNOSTIC_CODE(0x0066c8a0, nfs::car::Extra_66c8a0);

namespace nfs::car {

void NFS_THISCALL FillAttachedBodyMatrixFromInterface(void* face, void* output) {
    Matrix_66b4a0(static_cast<char*>(face) - 0x60, output);
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067be60, nfs::car::FillAttachedBodyMatrixFromInterface);
NFS_DIAGNOSTIC_CODE(0x0067be60, nfs::car::FillAttachedBodyMatrixFromInterface);
