#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "game/audio/state/listener_vectors.h"
#include "game/audio/state/audio_feature_gates.h"
#include "core/field.h"
#include "game/math/vectors/spanvector.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include "game/attrib/instances/attrib.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void NFS_THISCALL HandleRelease(CollectionHandle* self);
}  // namespace nfs::attrib
namespace nfs::sweep25 {
}  // namespace nfs::sweep25



// The per-object test of the woosh sweep: render/render005078e0.cpp
// (0x004FA1A0, TestWooshes_4fa1a0) is the only caller and hands it each
// object near the point together with the index of the woosh slot. The
// foreign map puts the body in zEAXSound2.obj; it is placed next to its
// caller.

namespace nfs::render {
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

// Callees of 0x004E5DA0, each checked against its own `ret`.
// Slot 0x24 answers a flag in al; slot 0x44 the collection of the object;
// slot 0x3C fills a 4x4 matrix (the body reads +0x14 and +0x30..+0x3C).
using Woosh4e5da0FlagFn = unsigned char NFS_THISCALL(void* self);
using Woosh4e5da0SourceFn = void* NFS_THISCALL(void* self);
using Woosh4e5da0MatrixFn = void NFS_THISCALL(void* self, void* out);
// 0x00452410 -- thiscall, bare `ret`: the class key of an instance. Ours.
using Woosh4e5da0ClassFn = unsigned NFS_THISCALL(void* instance);
// 0x00407CC0 -- thiscall, `ret 0x4`: binds a handle to a collection. Ours.
using Woosh4e5da0BindFn = void* NFS_THISCALL(
    ::nfs::attrib::CollectionHandle* self, const void* source);
// 0x0045A430 -- thiscall, bare `ret`: releases the handle. Ours.
using Woosh4e5da0ReleaseFn = void NFS_THISCALL(
    ::nfs::attrib::CollectionHandle* self);
// 0x00402240 -- cdecl, one word: the length of a vector, answered wide.
using Woosh4e5da0LengthFn = decltype(::nfs::math::Length3);
// 0x00401960 -- cdecl, two words: squared distance of x, y, z, wide.
using Woosh4e5da0DistanceFn = long double(const void* a, const void* b);
// 0x0045F640 -- cdecl, four words: out = a + b * scale.
using Woosh4e5da0ScaleAddFn = float* (void* out, const void* a, const void* b,
                                   float scale);
// 0x004D9BE0 -- thiscall, bare `ret`: pointer to the woosh type attribute.
using Woosh4e5da0TypeFn = const int* NFS_THISCALL(
    ::nfs::attrib::CollectionHandle* self);
// 0x004AB890 -- thiscall, bare `ret`: length of the vector at +0x50, wide.
using Woosh4e5da0SpeedFn = long double NFS_THISCALL(void* self);
// Slot 0x0C of the object at 0x00911F80: finds the receiver of an event;
// slot 0x0C of the receiver takes it. Both one word, callee pops.
using Woosh4e5da0FindFn = void* NFS_THISCALL(void* self, void* event);
using Woosh4e5da0PostFn = void NFS_THISCALL(void* self, void* event);

// 0x004E5DA0, 687 bytes. Tests whether `object` should raise a woosh from
// slot `index`. Nothing happens when the word 0x008F86F8 is zero, when slot
// 0x24 of the object says yes, when the class of its collection is not
// 0xCE70D7DB, or when byte +0x1D of the bound smackable layout is zero.
// The object's matrix comes from slot 0x3C. Two ways lead to the event:
// - m[1][1] > 0.8 (0x0089119C; 0x004E5E3C, mask 0x41 with jne to
//   0x004E5EFC otherwise, unordered too): the vector of the slot
//   (0x00914520 + 16 * index) must be at least 3.0 long (0x008959E4;
//   0x004E5E61, mask 0x5 with jnp: only strictly shorter leaves) and the
//   point {-y, 0, x} of the pair at 0x009144B0 + 8 * index must lie within
//   squared distance 144.0 (0x00891060; 0x004E5ED8, mask 0x41 with je:
//   only strictly farther leaves) of the matrix row 3 with its y zeroed;
//   the event kind is then the smackable's woosh type (0x004D9BE0).
// - otherwise the point 0x00914430[index] + 0x00914450[index] * the float
//   at 0x008EFA24 (0x0045F640), turned to {-y, z, x}, must lie within
//   squared distance 16.0 (0x008910F8; 0x004E5F81, mask 0x41 with je) of
//   row 3; the event kind is 0xC.
// The event block (0x004E5F9A..0x004E6024): +0x00 the kind, +0x04 the
// pointer 0x009142D0[index], +0x08 the length of the vector at +0x50 of
// that pointer's +0x34 (0x004AB890, rounded by `fstp`), +0x10 row 3 z,
// +0x14 minus row 3 x, +0x18 row 3 y, +0x20 word +0x08 of the object;
// +0x0C and +0x1C stay unwritten as in the original. The zeros the
// original stores first at +0x08 (0x004E5FA5), +0x10, +0x14, +0x18
// (0x004E5FAD..0x004E5FBD) and +0x20 (0x004E5FC5) are all overwritten at
// 0x004E5FD9..0x004E600D before the first read (the call at 0x004E6014;
// 0x004AB890 in between reads only its own object), so they are left out.
// In the first way the word row-3 y stored at +0x14 of the near point
// (0x004E5E9C) is overwritten with zero at 0x004E5EC3 before the call at
// 0x004E5ED3, so only the zero is written. The event goes to the receiver
// that slot 0x0C of 0x00911F80 finds, if any. The EH frame only releases
// the handle (FuncInfo 0x008CEFAC, no try blocks) and is not reproduced;
// the aligned stack only places the original's locals. cdecl, two words,
// bare `ret`.
void TestWoosh_4e5da0(void* object, int index) {
    if (Global<int>(NFS_ADDR(::nfs::audio::AudioGates().masterMask)) == 0) {
        return;
    }
    if (Slot<Woosh4e5da0FlagFn>(object, 0x24)(object) != 0) {
        return;
    }
    void* const source = Slot<Woosh4e5da0SourceFn>(object, 0x44)(object);
    if (::nfs::CodeAt<Woosh4e5da0ClassFn>(0x00452410u)(source) !=
        0xce70d7dbu) {
        return;
    }
    ::nfs::attrib::CollectionHandle smackable;
    ::nfs::CodeAt<Woosh4e5da0BindFn>(0x00407cc0u)(
        &smackable, Slot<Woosh4e5da0SourceFn>(object, 0x44)(object));
    if (*reinterpret_cast<const unsigned char*>(smackable.base + 0x1d) !=
        0) {
        alignas(16) unsigned char matrix[0x40];
        Slot<Woosh4e5da0MatrixFn>(object, 0x3c)(object, matrix);
        alignas(16) unsigned char here[0x10];
        alignas(16) unsigned char there[0x10];
        int kind = 0;
        bool post = false;
        if (At<float>(matrix, 0x14) > NFS_OBJ(sharedFloat0p8)) {
            // 0x004E5E50..0x004E5EF7.
            const long double length =
                ::nfs::Named<Woosh4e5da0LengthFn>(&::nfs::math::Length3)(
                    reinterpret_cast<const float*>(NFS_AT(bss_00914520) +
                                                   (index << 4)));
            if (!(length < NFS_OBJ(sharedFloat3))) {
                const volatile auto& position =
                    ::nfs::audio::ListenerCarPlanarPositions()[index];
                const long double second = position.y;
                const long double first = position.x;
                ::nfs::StoreWord<float>(there, 0x8, first);
                ::nfs::StoreWord<float>(there, 0x0, -second);
                At<unsigned>(here, 0x0) = At<unsigned>(matrix, 0x30);
                At<unsigned>(here, 0x8) = At<unsigned>(matrix, 0x38);
                At<unsigned>(here, 0xc) = At<unsigned>(matrix, 0x3c);
                At<unsigned>(here, 0x4) = 0;
                At<unsigned>(there, 0x4) = 0;
                if (!(::nfs::CodeAt<Woosh4e5da0DistanceFn>(0x00401960u)(
                          here, there) > NFS_OBJ(sharedFloat144))) {
                    kind = *::nfs::CodeAt<Woosh4e5da0TypeFn>(0x004d9be0u)(
                        &smackable);
                    post = true;
                }
            }
        } else {
            // 0x004E5EFC..0x004E5F95.
            At<unsigned>(here, 0x4) = At<unsigned>(matrix, 0x34);
            At<unsigned>(here, 0x0) = At<unsigned>(matrix, 0x30);
            At<unsigned>(here, 0x8) = At<unsigned>(matrix, 0x38);
            At<unsigned>(here, 0xc) = At<unsigned>(matrix, 0x3c);
            const unsigned slot = static_cast<unsigned>(index) << 4;
            ::nfs::CodeAt<Woosh4e5da0ScaleAddFn>(0x0045f640u)(
                there, reinterpret_cast<const void*>(NFS_ADDR(::nfs::audio::ListenerVectors().points) + slot),
                reinterpret_cast<const void*>(NFS_ADDR(::nfs::audio::ListenerVectors().directions) + slot),
                Global<float>(NFS_AT(data_008EFA24)));
            alignas(16) unsigned char turned[0x10];
            ::nfs::StoreWord<float>(turned, 0x0, -At<float>(there, 0x4));
            At<unsigned>(turned, 0x8) = At<unsigned>(there, 0x0);
            At<unsigned>(turned, 0x4) = At<unsigned>(there, 0x8);
            if (!(::nfs::CodeAt<Woosh4e5da0DistanceFn>(0x00401960u)(
                      here, turned) > NFS_OBJ(sharedFloat16))) {
                kind = 0xc;
                post = true;
            }
        }
        if (post) {
            // 0x004E5F9A..0x004E6024.
            alignas(16) unsigned char event[0x30];
            void* const owner = Global<void*>(NFS_AT(bss_009142D0) + index * 4);
            At<int>(event, 0x0) = kind;
            At<void*>(event, 0x4) = owner;
            const long double speed =
                ::nfs::CodeAt<Woosh4e5da0SpeedFn>(0x004ab890u)(
                    At<void*>(owner, 0x34));
            ::nfs::StoreWord<float>(event, 0x8, speed);
            ::nfs::StoreWord<float>(event, 0x14, -At<float>(matrix, 0x30));
            At<unsigned>(event, 0x10) = At<unsigned>(matrix, 0x38);
            At<unsigned>(event, 0x18) = At<unsigned>(matrix, 0x34);
            At<unsigned>(event, 0x20) = At<unsigned>(object, 0x8);
            void* const router = NFS_OBJ(bss_00911F80);
            void* const receiver =
                Slot<Woosh4e5da0FindFn>(router, 0xc)(router, event);
            if (receiver != nullptr) {
                Slot<Woosh4e5da0PostFn>(receiver, 0xc)(receiver, event);
            }
        }
    }
    ::nfs::Named<Woosh4e5da0ReleaseFn>(&::nfs::attrib::HandleRelease)(&smackable);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x004e5da0, nfs::render::TestWoosh_4e5da0);
NFS_DIAGNOSTIC_CODE(0x004e5da0, nfs::render::TestWoosh_4e5da0);
