#pragma once

#include "game/thread/system_mutex.h"

namespace nfs::copy {

struct LobbyRequestCounter { long activeRequests; unsigned unk_04; };
static_assert(sizeof(LobbyRequestCounter) == 8);

extern thread::SystemMutex lobbyRequestMutex __asm__("lobbyRequestMutex");
extern LobbyRequestCounter lobbyRequestCounter __asm__("lobbyRequestCounter");

namespace raw {
extern unsigned char lobbyRequestMutex[] __asm__("lobbyRequestMutex");
extern unsigned char lobbyRequestCounter[] __asm__("lobbyRequestCounter");
}

namespace at {
inline constexpr unsigned lobbyRequestMutex = 0x009b441cu;
inline constexpr unsigned lobbyRequestCounter = 0x009b4438u;
}

}  // namespace nfs::copy
