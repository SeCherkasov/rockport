#include "core/field.h"
#include "game/string/formatting/formatter.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"



// Trigger, zAnim.obj.

// Animation-player bodies of zAnim.obj, wave 2.

namespace nfs::anim {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0044CEF0, 58 bytes. Look the hash up in the scene at +0xC
// (0x0044B430, thiscall, `ret 0x4`); when found, print "Found Animation
// for trigger" (0x007C5E60, cdecl) and call slot +0x14 of the tree's
// object at +0x10 with 0. Answers false on every path. thiscall,
// `ret 0x4`.
using Find44cef0Fn = void* NFS_THISCALL(void* self, unsigned key);
using Stop44cef0Fn = void NFS_THISCALL(void* self, int value);

bool NFS_THISCALL Trigger_44cef0(void* self, unsigned hash) {
    void* const scene = At<void*>(self, 0xc);
    if (scene == nullptr) {
        return false;
    }
    void* const tree = ::nfs::CodeAt<Find44cef0Fn>(0x0044b430u)(scene, hash);
    if (tree != nullptr) {
        ::nfs::str::format::PrintfFormatter::PrintStandard(
            reinterpret_cast<const char*>(NFS_AT(rdata_008938AC)));
        void* const object = At<void*>(tree, 0x10);
        Slot<Stop44cef0Fn>(object, 0x14)(object, 0);
    }
    return false;
}

}  // namespace nfs::anim

NFS_BIND_CODE(0x0044cef0, nfs::anim::Trigger_44cef0);
NFS_DIAGNOSTIC_CODE(0x0044cef0, nfs::anim::Trigger_44cef0);
