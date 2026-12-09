#include "game/frontend/packages/package_manager.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"


// TakeChunkMessage, zFe2.obj.

namespace nfs::frontend {
// The early Current read and hot-chunk state read remain before record creation.
int TakeChunkMessage_585aa0(unsigned* message) {
    if (*message != 0x00030203u && *message != 0x00030210u) {
        return 0;
    }
    FEPackageManager* const manager = FEPackageManager::Current();
    const bool hot = FEPackageManager::IsCurrentlyHotChunking();
    static_cast<void>(manager);
    static_cast<void>(hot);
    FEPackageManager::AddHeaderToCurrent(
        reinterpret_cast<FEPackageChunk*>(message));
    return 1;
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x00585aa0, nfs::frontend::TakeChunkMessage_585aa0);
NFS_DIAGNOSTIC_CODE(0x00585aa0, nfs::frontend::TakeChunkMessage_585aa0);
