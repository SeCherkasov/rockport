#define NFS_COPY_DEFINITIONS
#include "core/original_data/copy.h"
#include "game/save/storage_defaults.h"

namespace nfs::save {

extern const char defaultSaveSearchPatternText[] __asm__("asteriskToken");

NFS_COPY_DATA(0x00908240)
constinit SaveSearchDefaults NFS_COPY_NAME(saveSearchDefaults){defaultSaveSearchPatternText, 0};
NFS_COPY_ALIAS(data_00908240, saveSearchDefaults, 0);

}  // namespace nfs::save
