#include "core/hook.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

namespace nfs::leaf {

// mov eax,[esp+4] / mov eax,[eax*4+Base] / ret
unsigned ReadSoundLookupWord(unsigned index) {
    return reinterpret_cast<const unsigned*>(NFS_AT(bss_009142B4))[index];
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x004abbe0, nfs::leaf::ReadSoundLookupWord);
NFS_DIAGNOSTIC_CODE(0x004abbe0, nfs::leaf::ReadSoundLookupWord);
