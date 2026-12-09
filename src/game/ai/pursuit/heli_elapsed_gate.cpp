#if !defined(__x86_64__)
#include "core/original_data/shared/early_shared_scalar_operands.h"
#endif
#include "game/ai/pursuit/aiactionhelipursuit.h"

#include "core/hook.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

namespace nfs::ai {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}  // namespace

// Primary table 89134C+0C, slot +0C. Native 406DD0 returns AL only;
// an unordered elapsed value follows the false branch.
bool NFS_THISCALL AIActionHeliPursuit::ElapsedExceedsLimit(
    const AIActionHeliPursuit* self) {
    #if defined(__x86_64__)
    return self->elapsed > 10.0f;
#else
    return self->elapsed > NFS_OBJ(earlySharedFloatTen, .value);
#endif
}

int NFS_THISCALL AIActionHeliPursuit::ResetTimers(AIActionHeliPursuit* self, int) {
    using TimerBits = unsigned __attribute__((may_alias));
    *reinterpret_cast<volatile TimerBits*>(&self->elapsed) = 0;
    *reinterpret_cast<volatile TimerBits*>(&self->maneuverTime) = 0;
    return 0;
}

}  // namespace nfs::ai

NFS_BIND_CODE(0x00406dd0, nfs::ai::AIActionHeliPursuit::ElapsedExceedsLimit);
NFS_DIAGNOSTIC_CODE(0x00406dd0, nfs::ai::AIActionHeliPursuit::ElapsedExceedsLimit);
NFS_BIND_CODE(0x00406df0, nfs::ai::AIActionHeliPursuit::ResetTimers);
NFS_DIAGNOSTIC_CODE(0x00406df0, nfs::ai::AIActionHeliPursuit::ResetTimers);
