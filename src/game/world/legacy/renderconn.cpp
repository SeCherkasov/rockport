#include "game/anim/legacy/canimplayer.h"
#include "game/render/particles/emittersystem.h"
#include "game/world/render/smackable_render_connection.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// RenderConn, zSim.obj.

namespace nfs::world {
// 0x006E7A00, 44 bytes. RenderConn::UpdateServices. cdecl, one stack word,
// bare `ret`: the same argument to four services in turn -- two free
// functions, the emitter system at 0x009166C0 and the animation player at
// 0x0090DAC4.
void RenderConn_UpdateServices(unsigned time) {
    using ServiceFn = void(unsigned);
    using UpdateFn = void NFS_THISCALL(void*, unsigned);
    SmackableRenderConnection::FetchData(time);
    ::nfs::CodeAt<ServiceFn>(0x0075c4b0u)(time);
    ::nfs::render::EmitterSystem::Current().Update(time);
    ::nfs::CodeAt<UpdateFn>(0x0044ced0u)(&::nfs::anim::WorldAnimationPlayer(),
                                         time);
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006e7a00, nfs::world::RenderConn_UpdateServices);
NFS_DIAGNOSTIC_CODE(0x006e7a00, nfs::world::RenderConn_UpdateServices);
