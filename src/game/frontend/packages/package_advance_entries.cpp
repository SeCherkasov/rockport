#include "game/frontend/packages/fepackage.h"

#include "core/hook.h"

// Native 0x005C1B30 holds both incoming words before any package publication.
// No incoming word is reread after a callback; ordinary typed arguments suffice.
NFS_BIND_CODE(0x005c1b30, nfs::frontend::FEPackage::AdvanceFrame);
NFS_DIAGNOSTIC_CODE(0x005c1b30, nfs::frontend::FEPackage::AdvanceFrame);
