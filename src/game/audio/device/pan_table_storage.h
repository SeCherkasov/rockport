#pragma once

namespace nfs::audio {

using PanTableRows = unsigned char*[6];
static_assert(sizeof(PanTableRows) == 0x18);

using PanTableAngles = float[5];
static_assert(sizeof(PanTableAngles) == 0x14);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern PanTableRows panTableRows;
extern PanTableAngles panTableAngles;
#endif

[[gnu::always_inline]] inline PanTableRows& PanRows() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return panTableRows;
#else
    return *reinterpret_cast<PanTableRows*>(0x009C226Cu);
#endif
}

[[gnu::always_inline]] inline PanTableAngles& PanAngles() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return panTableAngles;
#else
    return *reinterpret_cast<PanTableAngles*>(0x009C1FC4u);
#endif
}

}  // namespace nfs::audio
