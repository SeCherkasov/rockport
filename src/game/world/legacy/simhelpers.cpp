#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/render/device/occlusion_queries.h"
#include "game/stl/original_data/low_rdata.h"
#include <cstring>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "game/attrib/collections/collection_handle.h"
#include "game/memory/release_transport.h"
#include "game/memory/scalar_deleting_entry.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/world/legacy/class_008b05ac.h"
#include "core/original_data/shared/objects.h"
#include "game/camera/controllers/ice_manager_storage.h"

#include "game/memory/legacy/memory.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CopyMatrix4x4_444fe0(void* destination, const void* source);
}  // namespace nfs::math



// Bodies of zSim.obj that have no file of their own yet.

namespace nfs::world {
// 0x006CA410, 37 bytes. Clears the first 0x80 bytes of the object: the
// original walks two passes of eight, storing each word of the lower half
// together with its twin 0x40 higher; the stores do not overlap, so one
// fill of 32 words writes the same bytes. thiscall, bare `ret`.
void NFS_THISCALL Clear_6ca410(void* self) {
    ::nfs::FillWords(self, 0u, 0x20);
}

}  // namespace nfs::world

namespace nfs::world {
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

// 0x006CF9E0, 37 bytes. Releases the four interfaces held at 0x0093E03C..
// 0x0093E048 through slot 0x8 (COM Release: the object is pushed, ecx holds
// the table, the callee takes the word off) and clears each slot it
// released. Cdecl, bare `ret`.

void ReleaseAll_6cf9e0() {
    auto& state = ::nfs::render::OcclusionQueries::Global();
    ::nfs::render::OcclusionQueries::Release(state);
}

}  // namespace nfs::world

namespace nfs::world {
// 0x006E2930, 75 bytes. Tree erase below a node: until the nil flag
// (byte +0x25), the right subtree (+0x8) is erased by the same routine,
// the node's value is destroyed (0x006CEB00, thiscall), and the node goes
// back to gFastMem (0x005D0370, thiscall, `ret 0xc`, 40 bytes, tag
// 0x00890F10) before moving to its left child (+0x0, read first).
// thiscall, `ret 0x4`.
using Erase6e2930Fn = void NFS_THISCALL(void* self, void* node);

void NFS_THISCALL Erase_6e2930(void* self, void* node) {
    while (At<unsigned char>(node, 0x25) == 0) {
        ::nfs::Named<Erase6e2930Fn>(&::nfs::world::Erase_6e2930)(self, At<void*>(node, 0x8));
        void* const next = At<void*>(node, 0x0);
        ::nfs::attrib::ReleaseWorldNodeHandle(node);
        if (node != nullptr) {
            ::nfs::memory::FastMemFree(
                ::nfs::memory::kFastMem, node, 0x28,
                reinterpret_cast<const char*>(NFS_AT(stlPoolTag)));
        }
        node = next;
    }
}

}  // namespace nfs::world

namespace nfs::world {
namespace {

void* Offset(void* base, int delta) {
    return static_cast<unsigned char*>(base) + delta;
}

// The original moves these words with `mov` pairs; the fields are floats
// elsewhere, so the copy goes through memcpy and never reads them as one.
void CopyWord(void* to, const void* from) {
    std::memcpy(to, from, 4u);
}

}  // namespace


__attribute__((naked, noipa))
Class_008B05AC* NFS_THISCALL DeleteSceneTrackCameraBase(Class_008B05AC*, unsigned) {
    NFS_DELETE_AFTER_BASE_DISPATCH(NFS_AT(worldSimObjectDispatch), &memory::runtime::ReleaseUnspecified);
}

// 0x006EF2C0, 109 bytes. thiscall, `ret 0x10`. The two transforms go to
// +0x20 and +0x60 through 0x00444FE0 (cdecl, two words); +0x10 starts at
// one and takes +0x10 of the record at 0x008EE344 when
// ICEManager::GetCameraData (0x0047B3F0 on 0x008EE320, `ret 0x8`) finds the
// camera of `scene` and `track`.
void* NFS_THISCALL Construct_6ef2c0(void* self, unsigned scene,
                                    unsigned track, const void* first,
                                    const void* second) {
    auto* const object = static_cast<::nfs::world::Class_008B05AC*>(self);
    using CopyTransformFn = void(void* out, const void* in);
    object->field_0 = NFS_AT(worldSimObjectDispatch);
    object->field_4 = scene;
    object->field_8 = track;
    object->field_c = 0u;
    object->field_10 = 0x3f800000u;
    ::nfs::Named<CopyTransformFn>(&::nfs::math::CopyMatrix4x4_444fe0)(object->firstTransform, first);
    ::nfs::Named<CopyTransformFn>(&::nfs::math::CopyMatrix4x4_444fe0)(object->secondTransform, second);
    using CameraFn = void* NFS_THISCALL(void* self, unsigned scene,
                                        unsigned track);
    if (::nfs::CodeAt<CameraFn>(0x0047b3f0u)(
            reinterpret_cast<void*>(NFS_AT(iceManagerStorage)), scene, track) != nullptr) {
        void* const record = NFS_OBJ(iceManagerStorage, .field_24);
        if (record != nullptr) {
            CopyWord(Offset(self, 0x10), Offset(record, 0x10));
        }
    }
    return self;
}


unsigned NFS_THISCALL SceneTrackCameraSceneEntry(const Class_008B05AC* self) {
    static_assert(offsetof(Class_008B05AC, field_4) == 0x4);
    return self->field_4;
}

unsigned NFS_THISCALL SceneTrackCameraTrackEntry(const Class_008B05AC* self) {
    static_assert(offsetof(Class_008B05AC, field_8) == 0x8);
    return self->field_8;
}

// These table entries return a single x87 load from the saved scalar bits.
__attribute__((naked, noipa))
float NFS_THISCALL SceneTrackCameraDataScalar(const Class_008B05AC*) {
    asm volatile("flds %c0(%%ecx)\n\tret"
                 :: "i"(offsetof(Class_008B05AC, field_10)) : "memory");
}

__attribute__((naked, noipa))
float NFS_THISCALL SceneTrackCameraScalar0C(const Class_008B05AC*) {
    asm volatile("flds %c0(%%ecx)\n\tret"
                 :: "i"(offsetof(Class_008B05AC, field_c)) : "memory");
}

unsigned* NFS_THISCALL SceneTrackCameraFirstTransform(Class_008B05AC* self) {
    return self->firstTransform;
}

unsigned* NFS_THISCALL SceneTrackCameraSecondTransform(Class_008B05AC* self) {
    return self->secondTransform;
}

// CAnimMomentScene defaults from the base table at 0x008B05AC.
__attribute__((naked, noipa)) bool NFS_THISCALL MomentSceneControlsCamera(const Class_008B05AC*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

__attribute__((naked, noipa)) bool NFS_THISCALL MomentSceneFixesElevation(const Class_008B05AC*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

__attribute__((naked, noipa)) bool NFS_THISCALL PauseMomentScene(Class_008B05AC*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

__attribute__((naked, noipa)) bool NFS_THISCALL UnpauseMomentScene(Class_008B05AC*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

__attribute__((naked, noipa)) bool NFS_THISCALL MomentSceneIsPlaying(const Class_008B05AC*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006ca410, nfs::world::Clear_6ca410);
NFS_DIAGNOSTIC_CODE(0x006ca410, nfs::world::Clear_6ca410);
NFS_BIND_CODE(0x006cf9e0, nfs::world::ReleaseAll_6cf9e0);
NFS_DIAGNOSTIC_CODE(0x006cf9e0, nfs::world::ReleaseAll_6cf9e0);
NFS_BIND_CODE(0x006e2930, nfs::world::Erase_6e2930);
NFS_DIAGNOSTIC_CODE(0x006e2930, nfs::world::Erase_6e2930);
NFS_BIND_CODE(0x006ef2c0, nfs::world::Construct_6ef2c0);
NFS_DIAGNOSTIC_CODE(0x006ef2c0, nfs::world::Construct_6ef2c0);
NFS_BIND_CODE(0x006ef400, nfs::world::DeleteSceneTrackCameraBase);
NFS_DIAGNOSTIC_CODE(0x006ef400, nfs::world::DeleteSceneTrackCameraBase);

NFS_BIND_CODE(0x006ef330, nfs::world::SceneTrackCameraSceneEntry);
NFS_DIAGNOSTIC_CODE(0x006ef330, nfs::world::SceneTrackCameraSceneEntry);
NFS_BIND_CODE(0x006ef340, nfs::world::SceneTrackCameraTrackEntry);
NFS_DIAGNOSTIC_CODE(0x006ef340, nfs::world::SceneTrackCameraTrackEntry);

NFS_BIND_CODE(0x006ef350, nfs::world::MomentSceneControlsCamera);
NFS_DIAGNOSTIC_CODE(0x006ef350, nfs::world::MomentSceneControlsCamera);

NFS_BIND_CODE(0x006ef360, nfs::world::MomentSceneFixesElevation);
NFS_DIAGNOSTIC_CODE(0x006ef360, nfs::world::MomentSceneFixesElevation);

NFS_BIND_CODE(0x006ef380, nfs::world::PauseMomentScene);
NFS_DIAGNOSTIC_CODE(0x006ef380, nfs::world::PauseMomentScene);

NFS_BIND_CODE(0x006ef390, nfs::world::UnpauseMomentScene);
NFS_DIAGNOSTIC_CODE(0x006ef390, nfs::world::UnpauseMomentScene);

NFS_BIND_CODE(0x006ef3a0, nfs::world::MomentSceneIsPlaying);
NFS_DIAGNOSTIC_CODE(0x006ef3a0, nfs::world::MomentSceneIsPlaying);

NFS_BIND_CODE(0x006ef3c0, nfs::world::SceneTrackCameraDataScalar);
NFS_DIAGNOSTIC_CODE(0x006ef3c0, nfs::world::SceneTrackCameraDataScalar);
NFS_BIND_CODE(0x006ef3d0, nfs::world::SceneTrackCameraScalar0C);
NFS_DIAGNOSTIC_CODE(0x006ef3d0, nfs::world::SceneTrackCameraScalar0C);

NFS_BIND_CODE(0x006ef3e0, nfs::world::SceneTrackCameraFirstTransform);
NFS_DIAGNOSTIC_CODE(0x006ef3e0, nfs::world::SceneTrackCameraFirstTransform);
NFS_BIND_CODE(0x006ef3f0, nfs::world::SceneTrackCameraSecondTransform);
NFS_DIAGNOSTIC_CODE(0x006ef3f0, nfs::world::SceneTrackCameraSecondTransform);
