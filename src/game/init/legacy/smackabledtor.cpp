#include "game/sim/interface_list_storage.h"
#include "game/sim/original_data/owned_record_names.h"
#include "game/init/original_data/owned_record_names.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/legacy/class_008a7ca8.h"
#include "core/original_data/shared/objects.h"
#include "game/math/transforms/transform.h"

namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs {
unsigned HashString(const char* text);
}  // namespace nfs
namespace nfs::message {
unsigned* SmackableParams_TypeName(unsigned* out);
}  // namespace nfs::message
namespace nfs::stl {
}  // namespace nfs::stl



// Destroy, zMain.obj.

// zMain bodies taken from the x87 queue of round 90 %, wave 4.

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

}  // namespace

// 0x0063B790, 427 bytes. The destructor body of a placed smackable (the
// deleting wrapper is 0x006423C0). The vtable becomes 0x008A7CA8. The
// quaternion at +0x18 (copied into the frame as four words) is turned into
// a matrix (0x005CA910, cdecl), whose fourth row is replaced by the
// position at +0x8 and 1.0. When the key at +0x14 is set and the keyed
// table at 0x00930514 (count at 0x0093051C, eight bytes each; 0x005D51F0,
// cdecl) holds an object for it: when its slot +0x20 answers non-zero the
// trigger at +0x2C gets bit 0x100 of its +0x10 without a null check;
// otherwise a 0x5C-byte parameter block is built in the frame -- the type
// hash (SmackableParams::TypeName, 0x00620FF0, cdecl, writes one word),
// the name 0xA6B47FAC, a pointer to the block itself, the matrix at +0x10
// (`rep movs`), the byte +0x28 at +0x50, the object at +0x54 and 0 at
// +0x58 -- and 0x0041CB10 (cdecl, four words: the hash of the text at
// 0x008A7C9C and the first three words of the block by value) makes the
// smackable; when it answers zero, the trigger at +0x2C, if any, gets the
// same bit. The vtable ends as 0x008A66F8. thiscall, no stack words, bare
// `ret`.
void NFS_THISCALL Destroy_63b790(void* self) {
    auto* const obj = static_cast<::nfs::init::Class_008A7CA8*>(self);
    using SearchFn = void*(void* first, void* last, unsigned key);
    using TestFn = int NFS_THISCALL(void* object);
    using TypeFn = unsigned*(unsigned* out);
    using HashFn = unsigned(const char* text);
    using MakeFn = void*(unsigned name, unsigned type, unsigned hash,
                         void* params);

    obj->field_0 = NFS_AT(spawnSmackableEventBaseTable);
    unsigned quaternion[4];
    quaternion[0] = obj->field_18;
    quaternion[1] = obj->field_1c;
    quaternion[2] = obj->field_20;
    quaternion[3] = obj->field_24;
    unsigned matrix[16];
    ::nfs::math::QuaternionToAffine(quaternion, matrix);
    matrix[12] = obj->field_8;
    matrix[13] = obj->field_c;
    matrix[14] = obj->field_10;
    matrix[15] = 0x3f800000u;

    const unsigned key = obj->field_14;
    if (key != 0) {
        unsigned char* const first = Global<unsigned char*>(NFS_AT(carModelIdRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
        void* const node = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + Global<unsigned>(NFS_AT(carModelIdRegistry, 0xc)) * 8u, key);
        void* const object = node != nullptr ? At<void*>(node, 0x4) : nullptr;
        if (object != nullptr) {
            if (Slot<TestFn>(object, 0x20)(object) != 0) {
                At<unsigned>(At<void*>(self, 0x2c), 0x10) |= 0x100u;
            } else {
                const unsigned char kind = obj->field_28;
                alignas(4) unsigned char params[0x5c];
                static_assert(sizeof params == 0x5c,
                              "the block runs from [esp+0x3c] to the matrix");
                ::nfs::Named<TypeFn>(&::nfs::message::SmackableParams_TypeName)(
                    &At<unsigned>(params, 0x0));
                At<unsigned>(params, 0x4) = 0xa6b47facu;
                At<void*>(params, 0x8) = params;
                ::nfs::CopyWords(&At<unsigned>(params, 0x10), matrix, 16);
                At<unsigned char>(params, 0x50) = kind;
                At<void*>(params, 0x54) = object;
                At<unsigned char>(params, 0x58) = 0;
                const unsigned type = At<unsigned>(params, 0x0);
                const unsigned hash = At<unsigned>(params, 0x4);
                const unsigned name = ::nfs::Named<HashFn>(&::nfs::HashString)(
                    reinterpret_cast<const char*>(NFS_AT(smackableFactoryName)));
                if (::nfs::CodeAt<MakeFn>(0x0041cb10u)(name, type, hash,
                                                       params) == nullptr) {
                    void* const trigger = At<void*>(self, 0x2c);
                    if (trigger != nullptr) {
                        At<unsigned>(trigger, 0x10) |= 0x100u;
                    }
                }
            }
        }
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0063b790, nfs::init::Destroy_63b790);
NFS_DIAGNOSTIC_CODE(0x0063b790, nfs::init::Destroy_63b790);
