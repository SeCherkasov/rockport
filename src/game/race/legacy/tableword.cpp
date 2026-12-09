#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/location.h"
#include "game/race/original_data/objects.h"

namespace nfs::leaf {

// mov eax,[esp+4] / mov eax,[eax*4+Base] / ret
template <auto Base>
unsigned TableWord(unsigned index) {
    return reinterpret_cast<const unsigned*>(Base.Address())[index];
}

}  // namespace nfs::leaf

NFS_BIND_CODE(0x005d8900, nfs::leaf::TableWord<NFS_COPY_LOCATION(data_008F59D0)>);
NFS_DIAGNOSTIC_CODE(0x005d8900, nfs::leaf::TableWord<NFS_COPY_LOCATION(data_008F59D0)>);
