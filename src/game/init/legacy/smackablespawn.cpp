#include "game/sim/interface_list_storage.h"
#include "game/sim/original_data/owned_record_names.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/sim/registered_interface.h"
#include "game/car/physics/articulation_binding.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/sim/service_factory_registry.h"
#include "game/init/legacy/class_008a75c0.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* FindPairByKey_5d51f0(const void* first, const void* last, unsigned key);;
using FindPairByKey_5d51f0Fn = void*(const void* first, const void* last, unsigned key);;
}  // namespace nfs::stl

namespace nfs::math {
void MultiplyMatricesBuffered(const void* left, const void* right, void* result);;
using MultiplyMatricesBufferedFn = void(const void* left, const void* right, void* result);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::sweep06 {
}  // namespace nfs::sweep06



// The destructor body of the message that places a smackable on a world
// object (deleting wrapper 0x00642390, msvc/deletecount.cpp). Belongs next
// to init/smackabledtor.cpp, whose 0x0063B790 is the plain-placement
// sibling.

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

// 0x005D51F0: the keyed search, cdecl, three words.
using Search63b320Fn = void*(void* first, void* last, unsigned key);
// 0x00620B90: the packed quaternion and position as a matrix, thiscall,
// `ret 0x4`.
using Matrix63b320Fn = void NFS_THISCALL(void* self, float* out);
// 0x005CAB00: out = left * right, cdecl, three words.
using Multiply63b320Fn = void(const float* left, const float* right,
                              float* out);
// 0x0062B370: the 0x5C-byte smackable parameter block, thiscall,
// `ret 0x10`; answers the block.
using Params63b320Fn = unsigned* NFS_THISCALL(void* block,
                                              const float* matrix,
                                              unsigned kind, void* object,
                                              unsigned flag);
// 0x004023C0 UCrc32::UCrc32(const char*), thiscall, `ret 0x4`.
using Crc63b320Fn = unsigned* NFS_THISCALL(unsigned* self, const char* text);
// 0x0041CB10: the smackable factory, cdecl; reads four words (the caller
// reserves a fifth it never fills).
using Make63b320Fn = void*(unsigned name, unsigned type, unsigned hash,
                           void* params);
// 0x00401BB0 UMath::Scale(vector, factor), cdecl; the factor passed as its
// word.
using Scale63b320Fn = void(float* vector, unsigned factor);
using Plain63b320Fn = void NFS_THISCALL(void* self);
using Pointer63b320Fn = void* NFS_THISCALL(void* self);
using Word63b320Fn = unsigned NFS_THISCALL(void* self);
using Ask63b320Fn = unsigned char NFS_THISCALL(void* self);
using AskAt63b320Fn = unsigned char NFS_THISCALL(void* self, void* at);
using Test63b320Fn = int NFS_THISCALL(void* self, unsigned word);
using Make3_63b320Fn = void* NFS_THISCALL(void* self, unsigned x, unsigned y,
                                          unsigned z);
using Take63b320Fn = void NFS_THISCALL(void* self, void* at);

}  // namespace

// 0x0063B320, 817 bytes. The vtable becomes 0x008A75C0. With a key at
// +0x34 naming an object in the keyed table 0x00930514 (count 0x0093051C,
// eight bytes each): unless +0x28 is set the object's slot +0x70 must
// accept the position at +0x8, and unless +0x18 is set its slot +0x4C must
// answer zero for the word +0x8; its slot +0x5C then makes a part from the
// three words +0x8..+0x10. A part with no body (slot +0x40) is dropped
// through its slot +0x60. Otherwise the object's matrix (slot +0x3C) times
// the body's (0x00620B90) is the placement. Without +0x2C a parameter
// block is built (0x0062B370: the placement, 0, the part, +0x30 != 0) and
// 0x0041CB10 makes the smackable under UCrc32("Smackable") from its first
// three words; no smackable drops the part. With +0x2C the part's slot
// +0xC goes with the placement into a 0x48-byte event (vtable 0x008A6738)
// fired as 0x998C21C0, and the smackable stays null (the frame word
// [esp+0x14] set to 0 at 0x0063B38F). Either way +0x24 hands +0x8 to the
// object's slot +0x68 and +0x20 runs its slot +0x28. Only a smackable goes
// on: when +0x1C is above 0.0f (mask 0x41, `jne`) the vectors +0x38 and
// +0x48 scaled by it go to slots +0x60 and +0x64 of what its slot +0x54
// answers; then, when the object's slot +0x20 names a thing that does not
// answer its slot +0x24, +0x14 differs from the word at 0x0091DDBC and both
// the smackable and that thing yield the interface 0x00620C50 (0x00629C00),
// the joint 0x006718F0 binds them with 0, 0, 2. The vtable ends as
// 0x008A66F8. thiscall, no stack words, bare `ret`.
void NFS_THISCALL Destroy_63b320(void* self) {
    auto* const obj = static_cast<Class_008A75C0*>(self);
    obj->field_0 = NFS_AT(rdata_008A75B0, __builtin_offsetof(::nfs::copy::Rdata_008A75B0, field_10));

    const unsigned key = obj->field_34;
    if (key != 0) {
        unsigned char* const first = Global<unsigned char*>(NFS_AT(carModelIdRegistry, __builtin_offsetof(::nfs::copy::InterfaceListLayout, data)));
        void* const node = ::nfs::Named<::nfs::stl::FindPairByKey_5d51f0Fn>(&::nfs::stl::FindPairByKey_5d51f0)(
            first, first + Global<unsigned>(NFS_AT(carModelIdRegistry, 0xc)) * 8u, key);
        void* const object = node != nullptr ? At<void*>(node, 0x4) : nullptr;
        if (object != nullptr &&
            (obj->field_28 != 0 ||
             Slot<AskAt63b320Fn>(object, 0x70)(
                 object, &At<unsigned char>(self, 0x8)) != 0) &&
            (obj->field_18 != 0 ||
             Slot<Test63b320Fn>(object, 0x4c)(object,
                                              At<unsigned>(self, 0x8)) == 0)) {
            void* const part = Slot<Make3_63b320Fn>(object, 0x5c)(
                object, At<unsigned>(self, 0x8), obj->field_c,
                obj->field_10);
            if (part != nullptr) {
                void* const body = Slot<Pointer63b320Fn>(part, 0x40)(part);
                void* smackable = nullptr;
                bool drop = body == nullptr;
                if (body != nullptr) {
                    float own[16];
                    float local[16];
                    float placement[16];
                    Slot<Take63b320Fn>(object, 0x3c)(object, own);
                    ::nfs::CodeAt<Matrix63b320Fn>(0x00620b90u)(body, local);
                    ::nfs::Named<::nfs::math::MultiplyMatricesBufferedFn>(&::nfs::math::MultiplyMatricesBuffered)(local, own,
                                                                 placement);
                    if (obj->field_2c == 0) {
                        alignas(4) unsigned char block[0x5c];
                        const unsigned flag =
                            obj->field_30 != 0 ? 1u : 0u;
                        const unsigned* const params =
                            ::nfs::CodeAt<Params63b320Fn>(0x0062b370u)(
                                block, placement, 0u, part, flag);
                        const unsigned type = params[0];
                        const unsigned hash = params[1];
                        void* const pointer =
                            reinterpret_cast<void*>(params[2]);
                        unsigned name;
                        ::nfs::CodeAt<Crc63b320Fn>(0x004023c0u)(
                            &name, reinterpret_cast<const char*>(NFS_AT(smackableFactoryName)));
                        smackable = ::nfs::CodeAt<Make63b320Fn>(0x0041cb10u)(
                            name, type, hash, pointer);
                        drop = smackable == nullptr;
                    } else {
                        const unsigned word =
                            Slot<Word63b320Fn>(part, 0xc)(part);
                        unsigned event[0x12];
                        event[0] = NFS_AT(rdata_008A6738);
                        ::nfs::CopyWords(&event[1],
                                         reinterpret_cast<unsigned*>(placement),
                                         16);
                        event[17] = word;
                        ::nfs::sim::ServiceFactoryRegistry::Fire(0x998c21c0u,
                                                                 event);
                    }
                }
                if (drop) {
                    // 0x0063B4B0.
                    Slot<Plain63b320Fn>(part, 0x60)(part);
                } else {
                    // 0x0063B50F.
                    if (obj->field_24 != 0) {
                        Slot<Take63b320Fn>(object, 0x68)(
                            object, &At<unsigned char>(self, 0x8));
                    }
                    if (obj->field_20 != 0) {
                        Slot<Plain63b320Fn>(object, 0x28)(object);
                    }
                    if (smackable != nullptr) {
                        if (At<float>(self, 0x1c) > 0.0f) {
                            float first3[3];
                            float second3[3];
                            ::nfs::CopyWords(
                                reinterpret_cast<unsigned*>(first3),
                                &obj->field_38, 3);
                            ::nfs::CopyWords(
                                reinterpret_cast<unsigned*>(second3),
                                &obj->field_48, 3);
                            Scale63b320Fn* const scale =
                                ::nfs::CodeAt<Scale63b320Fn>(0x00401bb0u);
                            scale(first3, At<unsigned>(self, 0x1c));
                            scale(second3, At<unsigned>(self, 0x1c));
                            void* const a =
                                Slot<Pointer63b320Fn>(smackable, 0x54)(
                                    smackable);
                            Slot<Take63b320Fn>(a, 0x60)(a, first3);
                            void* const b =
                                Slot<Pointer63b320Fn>(smackable, 0x54)(
                                    smackable);
                            Slot<Take63b320Fn>(b, 0x64)(b, second3);
                        }
                        void* const thing =
                            Slot<Pointer63b320Fn>(object, 0x20)(object);
                        if ((thing == nullptr ||
                             Slot<Ask63b320Fn>(thing, 0x24)(thing) == 0) &&
                            obj->field_14 !=
                                NFS_OBJ(sharedNullGameKey) &&
                            thing != nullptr) {
                            void* smackableSide;
                            void* thingSide;
                            if (static_cast<::nfs::sim::RegisteredInterface*>(smackable)->FindAndPublishKey(
                                    ::nfs::CodeAddress(0x00620c50u), &smackableSide) != 0 &&
                                static_cast<::nfs::sim::RegisteredInterface*>(thing)->FindAndPublishKey(
                                    ::nfs::CodeAddress(0x00620c50u), &thingSide) != 0) {
                                const unsigned id = obj->field_14;
                                ::nfs::car::ArticulationRegistry::BuildNamedHitch(
                                    thingSide, id, smackableSide, id,
                                    nullptr, nullptr, 2);
                            }
                        }
                    }
                }
            }
        }
    }
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::init

NFS_BIND_CODE(0x0063b320, nfs::init::Destroy_63b320);
NFS_DIAGNOSTIC_CODE(0x0063b320, nfs::init::Destroy_63b320);
