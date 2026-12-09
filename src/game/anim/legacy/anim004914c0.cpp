#include "game/sim/cinematic_storage.h"
#include "game/anim/resources/animation_library_allocators.h"
#include "game/anim/resources/animation_allocator_storage.h"
#include "game/anim/legacy/canimscene.h"
#include "game/file/streams/static_streams.h"
#include "game/string/formatting/formatter.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float* QuaternionToMatrix3(const float* quaternion, float* result);;
using QuaternionToMatrix3Fn = float*(const float* quaternion, float* result);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL Destroy_4a9250(void* self);
}  // namespace nfs::audio


// Animation bodies of zAnim.obj and zEagl4Anim.obj, wave 2, second file.

namespace nfs::anim {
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

// The EAGL allocator pair: the words at 0x008EE4D0 (alloc) and 0x008EE4D4
// (free) hold cdecl functions.
using EaglFreeFn = void(void* block, unsigned size);
// 0x0048EB40: finds the record of a key, thiscall, `ret 0x4`.
using FindRecordFn = void* NFS_THISCALL(void* table, unsigned short key);

}  // namespace

// 0x004914C0, 56 bytes. Frees the two arrays of the object through the
// EAGL free: +0x420 of +0x10 words (size in bytes) and +0x424 of +0x10
// bytes, each only when set. The pointers are left as they are. Thiscall,
// bare `ret`.
void NFS_THISCALL FreeArrays_4914c0(void* self) {
    if (void* const words = At<void*>(self, 0x420u); words != nullptr) {
        ::nfs::anim::ReadAnimationReleaser<EaglFreeFn>()(words, At<unsigned>(self, 0x10u) << 2);
    }
    if (void* const bytes = At<void*>(self, 0x424u); bytes != nullptr) {
        ::nfs::anim::ReadAnimationReleaser<EaglFreeFn>()(bytes, At<unsigned>(self, 0x10u));
    }
}

// Slot +0x4 of the child: its count, thiscall, no stack words.
using Count445450Fn = int NFS_THISCALL(void* child);
// Slot +0x10 of the child: thiscall, one stack word.
using Visit445450Fn = void NFS_THISCALL(void* child, int index);

// 0x00445450, 50 bytes. When +0x14 is set, asks it for its count (slot
// +0x4) and runs its slot +0x10 on every index below it, the child re-read
// each step. Thiscall, bare `ret`.
void NFS_THISCALL VisitAll_445450(void* self) {
    void* const child = At<void*>(self, 0x14u);
    if (child == nullptr) {
        return;
    }
    const int count = Slot<Count445450Fn>(child, 0x4u)(child);
    for (int index = 0; index < count; ++index) {
        void* const current = At<void*>(self, 0x14u);
        Slot<Visit445450Fn>(current, 0x10u)(current, index);
    }
}

// The hook stored at 0x009117E8: cdecl (format, va_list).
using Print492070HookFn = int(const char* format, __builtin_va_list args);
// 0x007C9140: cdecl (stream, format, va_list).

// 0x00492070, 49 bytes. printf without a level: the hook at 0x009117E8
// gets (format, va_list), or with no hook the stream 0x00906350 gets them
// through 0x007C9140; the printer's answer is returned. The unlevelled twin
// of 0x004920C0. Cdecl, variadic, bare `ret`.
int Print_492070(const char* format, ...) {
    __builtin_va_list args;
    __builtin_va_start(args, format);
    Print492070HookFn* const hook = Global<Print492070HookFn*>(NFS_AT(bss_009117E8));
    int answer;
    if (hook != nullptr) {
        answer = hook(format, args);
    } else {
        answer = ::nfs::str::format::PrintfFormatter::FormatStream(
            file::StandardOutputStream(), format, args);
    }
    __builtin_va_end(args);
    return answer;
}

// 0x00492AB0: quaternion to a 3x3 matrix, cdecl (quaternion, out); it
// writes nine floats.
using Rotation492b80Fn = float* (const float* quaternion, float* matrix);
// 0x00492790: thiscall, `ret 0x8` (matrix, extra).
using Apply492b80Fn = void NFS_THISCALL(void* self, const float* matrix,
                                        unsigned extra);

// 0x00492B80, 48 bytes. Turns `quaternion` into a 3x3 matrix in a local of
// 0x24 bytes through 0x00492AB0 and applies it with `extra` through
// 0x00492790. Thiscall, `ret 0x8`.
void NFS_THISCALL ApplyRotation_492b80(void* self, const float* quaternion,
                                       unsigned extra) {
    float matrix[9];
    static_assert(sizeof(matrix) == 0x24, "0x00492AB0 writes nine floats");
    ::nfs::Named<::nfs::math::QuaternionToMatrix3Fn>(&::nfs::math::QuaternionToMatrix3)(quaternion, matrix);
    ::nfs::CodeAt<Apply492b80Fn>(0x00492790u)(self, matrix, extra);
}

// 0x0048EB80, 46 bytes. Finds `key` through 0x0048EB40 and stores the
// record's +0x4 word at `out`: true when found, false (al only)
// otherwise. Thiscall, `ret 0x8`.
bool NFS_THISCALL FetchWord_48eb80(void* self, unsigned short key,
                                   unsigned* out) {
    void* const record = ::nfs::CodeAt<FindRecordFn>(0x0048eb40u)(self, key);
    if (record == nullptr) {
        return false;
    }
    *out = At<unsigned>(record, 0x4u);
    return true;
}

// Slot +0x4C of the current scene holder: the scene, thiscall.
using Scene44b190Fn = void* NFS_THISCALL(void* holder);
// 0x0044B190, 43 bytes. RenderAnimSceneEffects: when the holder at
// 0x009885C8 has a scene (its slot +0x4C), renders its effects with `view`
// and bit 11 of `flags` only. Cdecl, bare `ret`.
void RenderSceneEffects_44b190(unsigned view, unsigned flags) {
    void* const holder = Global<void*>(::nfs::sim::CinematicDirectorAddress());
    if (holder == nullptr) {
        return;
    }
    void* const scene = Slot<Scene44b190Fn>(holder, 0x4cu)(holder);
    if (scene == nullptr) {
        return;
    }
    static_cast<CAnimScene*>(scene)->RenderEffects(view, flags & 0x800u);
}

// Slot +0x30 of the manager at 0x009117F4: thiscall, one stack word.
using Release48f6d0Fn = void NFS_THISCALL(void* manager, unsigned item);

// 0x0048F6D0, 43 bytes. Releases the items of `record` (count word +0x8,
// words from +0xC) from last to first through slot +0x30 of the manager
// at 0x009117F4, which is re-read each step. Cdecl, bare `ret`.
void ReleaseItems_48f6d0(void* record) {
    int index = static_cast<int>(At<unsigned short>(record, 0x8u)) - 1;
    for (; index >= 0; --index) {
        void* const manager = ::nfs::anim::CurrentAnimationChannelManager();
        Slot<Release48f6d0Fn>(manager, 0x30u)(
            manager, At<unsigned>(record, 0xcu + index * 4u));
    }
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x004914c0, nfs::anim::FreeArrays_4914c0);
NFS_DIAGNOSTIC_CODE(0x004914c0, nfs::anim::FreeArrays_4914c0);
NFS_BIND_CODE(0x00445450, nfs::anim::VisitAll_445450);
NFS_DIAGNOSTIC_CODE(0x00445450, nfs::anim::VisitAll_445450);
NFS_BIND_CODE(0x00492070, nfs::anim::Print_492070);
NFS_DIAGNOSTIC_CODE(0x00492070, nfs::anim::Print_492070);
NFS_BIND_CODE(0x00492b80, nfs::anim::ApplyRotation_492b80);
NFS_DIAGNOSTIC_CODE(0x00492b80, nfs::anim::ApplyRotation_492b80);
NFS_BIND_CODE(0x0048eb80, nfs::anim::FetchWord_48eb80);
NFS_DIAGNOSTIC_CODE(0x0048eb80, nfs::anim::FetchWord_48eb80);
NFS_BIND_CODE(0x0044b190, nfs::anim::RenderSceneEffects_44b190);
NFS_DIAGNOSTIC_CODE(0x0044b190, nfs::anim::RenderSceneEffects_44b190);
NFS_BIND_CODE(0x0048f6d0, nfs::anim::ReleaseItems_48f6d0);
NFS_DIAGNOSTIC_CODE(0x0048f6d0, nfs::anim::ReleaseItems_48f6d0);
