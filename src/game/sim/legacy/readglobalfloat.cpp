#include "game/sim/clock.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

// ReadGlobalFloat, zLua.obj.

namespace nfs::math {
// 0x006E8DE0, restored in src/game/math/legacy/rawmath.cpp.
}  // namespace nfs::math

namespace nfs::sweep10 {
// ---------------------------------------------------------------------------
// Small forwarding stubs. None of these are Lua; they read as compiler-made
// wrappers around one call or one pair of global-field writes.

// 0x00604CD0 -- two instructions, `call LoadGlobal9885d8; ret`.
float ReadGlobalFloat9885d8() { return ::nfs::sim::SimulationClock::ElapsedSeconds(); }


}  // namespace nfs::sweep10

NFS_BIND_CODE(0x00604cd0, nfs::sweep10::ReadGlobalFloat9885d8);
NFS_DIAGNOSTIC_CODE(0x00604cd0, nfs::sweep10::ReadGlobalFloat9885d8);
