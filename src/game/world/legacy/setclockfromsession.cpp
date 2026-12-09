#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "game/race/session/session_race_settings.h"
#include "game/net/rooms/lobbycore.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// SetClockFromSession, zWorld.obj.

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

// 0x00735B60, 119 bytes. Sets the time of day from the session clock: the
// singleton (0x00794F80) gives its session (0x0078B720, thiscall), whose
// number under the key 'mits' (0x00840AA0, cdecl, two words -- the key is
// pushed first at 0x00735B68 and is the SECOND argument) is taken modulo
// 3600, times 1000, as unsigned, times the float at 0x008B474C. Not less
// than 1.0 (mask 0x5, `jnp` at 0x00735BBA: unordered too) it is replaced
// by 0x00890D3C minus it. Stored as a float at +0x8 of the block +0x18C of
// the object whose pointer is at 0x0091CF90 (read before the calls), then
// 0x005A3590 runs and 0x009B08A4 is cleared. Cdecl, bare `ret`.
using Clock735b60NumberFn = int(net::SessionRequestQueue* session, unsigned key);

void NFS_THISCALL SetClockFromSession_735b60(void* /*self*/) {
    unsigned char* const block =
        Global<unsigned char*>(NFS_AT(bss_0091CF90)) + 0x18c;
    auto* const session = net::LobbyCore::RequestQueue(net::LobbyCore::Global());
    const unsigned number = static_cast<unsigned>(
        ::nfs::CodeAt<Clock735b60NumberFn>(0x00840aa0u)(session,
                                                         0x7374696du));
    const unsigned millis = (number % 3600u) * 1000u;
    long double value =
        static_cast<long double>(millis) * NFS_OBJ(millisecondHourPhaseScale);
    if (!(value < 1.0L)) {
        value = NFS_OBJ(earlySharedFloatTwo) - value;
    }
    At<float>(block, 0x8) = static_cast<float>(value);
    ::nfs::race::SessionRaceSettings::LaunchFreeRoam();
    NFS_OBJ(bss_009B08A4) = 0;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00735b60, nfs::world::SetClockFromSession_735b60);
NFS_DIAGNOSTIC_CODE(0x00735b60, nfs::world::SetClockFromSession_735b60);
