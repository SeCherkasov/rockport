#pragma once

namespace nfs::world {

// Size query slots of the copied world service tables. The packet layouts
// and implementations stay in their respective connection owners.
unsigned WorldBodyServicePacketSize();
unsigned WorldEffectServicePacketSize();

}  // namespace nfs::world
