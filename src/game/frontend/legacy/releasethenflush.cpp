#include "game/video/playback/movie_playback_state.h"
#include "game/memory/runtime_memory.h"
#include "game/world/roads/trackstreamer.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned NFS_THISCALL Release_525e60(void* self);;
using Release_525e60Fn = unsigned NFS_THISCALL(void* self);;
}  // namespace nfs::frontend

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// ReleaseThenFlush, zFe.obj.

namespace nfs::sweep48 {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
using SelfFn = unsigned NFS_THISCALL (void* self);                             // ret
using OperatorDeleteFn = int (void* block);

inline void Delete(void* block) {
    ::nfs::memory::runtime::Release(block);
}

}  // namespace

// ---------------------------------------------------------------------
// 0x0054F310 -- release the object in ds:0x0091CB10 and reset ds:0x008F3814
// to -1, then hand control to 0x00731160 on the object at 0x009AA9D0. The
// original leaves by `jmp`, so that call's answer is this function's answer
// and the result is passed through rather than dropped.
// ---------------------------------------------------------------------
unsigned ReleaseThenFlush_54f310() {
    using SelfAnswerFn = unsigned NFS_THISCALL(void* self);

    void* owned = Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player));
    Global<unsigned>(NFS_AT(data_008F3814)) = 0xffffffffu;
    if (owned != nullptr) {
        ::nfs::Named<::nfs::frontend::Release_525e60Fn>(&::nfs::frontend::Release_525e60)(owned);
        Delete(owned);
        Global<::nfs::video::MoviePlayer*>(NFS_ADDR(::nfs::video::MoviePlayback().player)) = nullptr;
    }
    return ::nfs::CodeAt<SelfAnswerFn>(0x00731160u)(
        &::nfs::world::TrackStreamer::Current());
}

}  // namespace nfs::sweep48

NFS_BIND_CODE(0x0054f310, nfs::sweep48::ReleaseThenFlush_54f310);
NFS_DIAGNOSTIC_CODE(0x0054f310, nfs::sweep48::ReleaseThenFlush_54f310);
