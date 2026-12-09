#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/legacy/frontend_thread_worker.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::thread {
}  // namespace nfs::thread



// SetPriority, zFe.obj.

namespace nfs::frontend {
namespace {

unsigned char* Bytes_50d700(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}
using PriorityFn_526520 = unsigned(void* thread, unsigned level);

}  // namespace

// 0x00526520, 23 bytes, slot 7 of 0x0089CCE0. Stores the level at +0x20
// and applies it to the thread at +0x14 (0x007EC377, cdecl: thread,
// level); eax is the callee's. Thiscall, one stack word, `ret 0x4`.
unsigned NFS_THISCALL SetPriority_526520(void* self, unsigned level) {
    auto* const obj = static_cast<FrontendThreadWorker*>(self);
    obj->field_20 = level;
    return ::nfs::CodeAt<PriorityFn_526520>(0x007ec377u)(
        Bytes_50d700(self, 0x14u), level);
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00526520, nfs::frontend::SetPriority_526520);
NFS_DIAGNOSTIC_CODE(0x00526520, nfs::frontend::SetPriority_526520);
