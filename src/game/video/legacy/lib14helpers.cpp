#include "core/field.h"
#include "game/video/playback/movie_memory_hooks.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/legacy/class_008c27a8.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
void NFS_THISCALL ReleaseSurface_7f9e28(void* self);
}  // namespace nfs::video



// Bodies of EA library unit 14 that have no file of their own yet.

namespace nfs::video {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x007F9CE8, 33 bytes. Deleting destructor: stores the vtable 0x008C27A8
// and, with bit 0 of the flags, frees self through the hook whose pointer
// lives at 0x00909E58 (cdecl, one word). Answers self. thiscall, ret 0x4.
using Free7f9ce8Fn = void(void* block);

void* NFS_THISCALL Delete_7f9ce8(void* self, unsigned flags) {
    auto* const obj = static_cast<::nfs::video::Class_008C27A8*>(self);
    obj->field_0 = NFS_AT(rdata_008C279C, 0xc);
    if ((flags & 1u) != 0) {
        ::nfs::video::MovieReleaseHook<Free7f9ce8Fn>()(self);
    }
    return self;
}

}  // namespace nfs::video

namespace nfs::video {
// 0x007FA354, 32 bytes. Deleting destructor: releases the surface
// (0x007F9E28, thiscall, `ret`) and, with bit 0 of the flags, frees self
// through the hook whose pointer lives at 0x00909E58 (cdecl, one word).
// Answers self. thiscall, ret 0x4.
using Release7fa354Fn = void NFS_THISCALL(void* self);
using Free7fa354Fn = void(void* block);

void* NFS_THISCALL Delete_7fa354(void* self, unsigned flags) {
    ::nfs::Named<Release7fa354Fn>(&::nfs::video::ReleaseSurface_7f9e28)(self);
    if ((flags & 1u) != 0) {
        ::nfs::video::MovieReleaseHook<Free7fa354Fn>()(self);
    }
    return self;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f9ce8, nfs::video::Delete_7f9ce8);
NFS_DIAGNOSTIC_CODE(0x007f9ce8, nfs::video::Delete_7f9ce8);
NFS_BIND_CODE(0x007fa354, nfs::video::Delete_7fa354);
NFS_DIAGNOSTIC_CODE(0x007fa354, nfs::video::Delete_7fa354);
