#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/anim/original_data/objects.h"

namespace nfs::leaf {

// mov al,[esp+4] / mov ds:G,al / ret
template <auto G>
void SetGlobalByte(unsigned value) {
    *reinterpret_cast<unsigned char*>(G.Address()) = static_cast<unsigned char>(value);
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x00446380, nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(data_0090DA74)>);
NFS_DIAGNOSTIC_CODE(0x00446380, nfs::leaf::SetGlobalByte<NFS_COPY_LOCATION(data_0090DA74)>);
