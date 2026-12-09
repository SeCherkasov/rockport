#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/sim/interface_list_storage.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/attrib/database/database.h"
#include "core/fill.h"
#include "game/sim/effect.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/init/legacy/class_008a71a8.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
float* QuaternionAxisY(const float* quaternion, float* result);;
using QuaternionAxisYFn = float*(const float* quaternion, float* result);;
}  // namespace nfs::math
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

namespace nfs::math {
void TransformPoint(const float* point, const void* matrix, float* result);;
using TransformPointFn = void(const float* point, const void* matrix, float* result);;
void TransformVector_401670(const void* vector, const void* matrix, void* out);;
using TransformVector_401670Fn = void(const void* vector, const void* matrix, void* out);;
void InvertRigidTransformInPlace(void* matrix);;
using InvertRigidTransformInPlaceFn = void(void* matrix);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::message {
void* NFS_THISCALL FindEntry_620c60(void* self, unsigned key);
}  // namespace nfs::message
namespace nfs::stl {
}  // namespace nfs::stl



// The destructor body of the event that fires an effect at a part of a
// world object (deleting wrapper 0x00640ED0, msvc/deletecount.cpp).
// Belongs next to init/eventdestructors.cpp, whose 0x0063BAF0 fires the
// same Sim::Effect at a vehicle.

namespace nfs::init {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

// 0x00454640 Attrib::StringToKey, cdecl, one word.
using Key63aa10Fn = unsigned(const char* text);
// 0x005D51F0: the keyed search, cdecl, three words.
using Search63aa10Fn = void*(void* first, void* last, unsigned key);
// 0x00401D70 UMath::Clamp(value, low, high), cdecl, answers in st(0);
// the words go as they are.
using Clamp63aa10Fn = float(unsigned value, unsigned low,
                                  unsigned high);
// 0x00620C60: the part of a body by its key, thiscall, `ret 0x4`.
using Part63aa10Fn = void* NFS_THISCALL(void* body, unsigned key);
// 0x00620B40: the part's packed offset as three floats, thiscall,
// `ret 0x4`.
using Offset63aa10Fn = void NFS_THISCALL(void* part, float* out);
// 0x00486610 UMath::RotateTranslate(point, matrix, out), cdecl.
using RotateTranslate63aa10Fn = void(const float* point, const float* matrix,
                                     float* out);
// 0x005CA7B0: the up axis of a quaternion (writes three floats), cdecl.
using Up63aa10Fn = float* (const float* quaternion, float* out);
// 0x00401670 UMath::Rotate(vector, matrix, out), cdecl.
using Rotate63aa10Fn = void(const float* vector, const float* matrix,
                            float* out);
// 0x00401B80 UMath::Scale(vector, factor, out), cdecl; the factor as its
// word.
using Scale63aa10Fn = void(const float* vector, unsigned factor, float* out);
// 0x005C8CC0 OrthoInverse(matrix), cdecl.
using Invert63aa10Fn = void(float* matrix);
// 0x006F4430 Sim::Effect::Fire, cdecl, seven words.

using Ask63aa10Fn = unsigned char NFS_THISCALL(void* self);
using Pointer63aa10Fn = void* NFS_THISCALL(void* self);
using Take63aa10Fn = void NFS_THISCALL(void* self, float* out);
using Emit63aa10Fn = void NFS_THISCALL(void* self, unsigned key,
                                       void* effect, float* position,
                                       float* velocity, bool inverse);

}  // namespace

// 0x0063AA10, 740 bytes. The vtable becomes 0x008A71A8. The name at +0x8
// is a collection of the class 0xEBCEE74C; the key at +0x20 names an
// object in the keyed table 0x00930514 (count 0x0093051C, eight bytes
// each), which unless +0x1C is set must not answer its slot +0x24. The
// strength +0x10 is clamped to [0, 1] (stored as a float); the position
// starts as the translation row of the object's matrix (slot +0x3C) and
// the direction as (0, strength, 0). Unless +0xC is the word at
// 0x0091DDBC, the body (slot +0x40, required) gives the part +0xC
// (0x00620C60, required); the part's offset through the matrix is the
// position, and the up axis of its packed quaternion (four shorts times
// the float at 0x00896AB8) turned by the matrix and scaled by the strength
// the direction. When +0x14 is that word too the effect is fired
// (0x006F4430) with the object's slot +0xC as owner and the word +0x4 of
// its slot +0x44 (slot +0x44 asked first; its 0, 0 and that word are
// pushed before slot +0xC runs). Otherwise, with +0x18 set, both go
// through the inverse of the matrix (0x005C8CC0 on a copy), and the
// object's slot +0x74 gets +0x14, the collection, both vectors and
// +0x18 != 0. The vtable ends as 0x008A66F8. thiscall, no stack words,
// bare `ret`; the EH frame only unwinds.
void NFS_THISCALL Destroy_63aa10(void* self) {
    auto* const obj = static_cast<Class_008A71A8*>(self);
    obj->field_0 = NFS_AT(rdata_008A7194, __builtin_offsetof(::nfs::copy::Rdata_008A7194, field_14));

    const char* const name = At<const char*>(self, 0x8);
    if (name != nullptr) {
        const unsigned key = ::nfs::Named<Key63aa10Fn>(&::nfs::HashString)(name);
        void* const effect =
            ::nfs::attrib::Database::FindCollection(0xebcee74cu, key);
        const unsigned handle = obj->field_20;
        if (effect != nullptr && handle != 0) {
            unsigned char* const first = Global<unsigned char*>(NFS_AT(carModelIdRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
            void* const node = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
                first, first + Global<unsigned>(NFS_AT(carModelIdRegistry, 0xc)) * 8u, handle);
            void* const object =
                node != nullptr ? At<void*>(node, 0x4) : nullptr;
            if (object != nullptr &&
                (obj->field_1c != 0 ||
                 Slot<Ask63aa10Fn>(object, 0x24)(object) == 0)) {
                const float strength = static_cast<float>(
                    ::nfs::CodeAt<Clamp63aa10Fn>(0x00401d70u)(
                        obj->field_10, 0u, 0x3f800000u));
                unsigned strengthWord;
                __builtin_memcpy(&strengthWord, &strength, 4);

                float matrix[16];
                Slot<Take63aa10Fn>(object, 0x3c)(object, matrix);
                float position[3];
                ::nfs::CopyWords(position, &matrix[12], 3);
                // Written as words, read only by the callees as floats.
                unsigned directionWords[3];
                float* const direction =
                    reinterpret_cast<float*>(directionWords);
                directionWords[0] = 0;
                directionWords[1] = strengthWord;
                directionWords[2] = 0;

                bool go = true;
                if (obj->field_c != NFS_OBJ(sharedNullGameKey)) {
                    // 0x0063AB42..0x0063AC18.
                    go = false;
                    void* const body =
                        Slot<Pointer63aa10Fn>(object, 0x40)(object);
                    if (body != nullptr) {
                        void* const part =
                            ::nfs::Named<Part63aa10Fn>(&::nfs::message::FindEntry_620c60)(
                                body, obj->field_c);
                        if (part != nullptr) {
                            go = true;
                            float offset[3];
                            ::nfs::CodeAt<Offset63aa10Fn>(0x00620b40u)(
                                part, offset);
                            ::nfs::Named<::nfs::math::TransformPointFn>(&::nfs::math::TransformPoint)(offset, matrix, position);
                            const float unit = Global<const float>(NFS_AT(sharedSigned16NormalizationScale));
                            volatile float quaternion[4];
                            quaternion[0] =
                                static_cast<float>(At<short>(part, 0x0)) * unit;
                            quaternion[1] =
                                static_cast<float>(At<short>(part, 0x2)) * unit;
                            quaternion[2] =
                                static_cast<float>(At<short>(part, 0x4)) * unit;
                            quaternion[3] =
                                static_cast<float>(At<short>(part, 0x6)) * unit;
                            ::nfs::Named<::nfs::math::QuaternionAxisYFn>(&::nfs::math::QuaternionAxisY)(
                                const_cast<const float*>(quaternion),
                                direction);
                            ::nfs::Named<::nfs::math::TransformVector_401670Fn>(&::nfs::math::TransformVector_401670)(
                                direction, matrix, direction);
                            ::nfs::CodeAt<Scale63aa10Fn>(0x00401b80u)(
                                direction, strengthWord, direction);
                        }
                    }
                }

                if (go) {
                    const unsigned target = obj->field_14;
                    if (target == NFS_OBJ(sharedNullGameKey)) {
                        // 0x0063ACAA.
                        void* const subject = At<void*>(
                            Slot<Pointer63aa10Fn>(object, 0x44)(object), 0x4);
                        void* const owner =
                            Slot<Pointer63aa10Fn>(object, 0xc)(object);
                        ::nfs::sim::SimEffect::Fire(
                            effect, position, direction, owner, subject,
                            nullptr, nullptr);
                    } else {
                        // 0x0063AC2A..0x0063ACA8.
                        if (obj->field_18 != 0) {
                            float inverse[16];
                            ::nfs::CopyWords(inverse, matrix, 16);
                            ::nfs::Named<::nfs::math::InvertRigidTransformInPlaceFn>(&::nfs::math::InvertRigidTransformInPlace)(inverse);
                            ::nfs::Named<::nfs::math::TransformPointFn>(&::nfs::math::TransformPoint)(position, inverse, position);
                            ::nfs::Named<::nfs::math::TransformVector_401670Fn>(&::nfs::math::TransformVector_401670)(
                                direction, inverse, direction);
                        }
                        Slot<Emit63aa10Fn>(object, 0x74)(
                            object, obj->field_14, effect,
                            position, direction,
                            obj->field_18 != 0);
                    }
                }
            }
        }
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0063aa10, nfs::init::Destroy_63aa10);
NFS_DIAGNOSTIC_CODE(0x0063aa10, nfs::init::Destroy_63aa10);
