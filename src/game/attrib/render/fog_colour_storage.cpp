#include "game/attrib/render/fog_colour_storage.h"
#include <cstring>
#if defined(__x86_64__)
namespace nfs::copy {
// Exact initial words;6D6CF0 updates field_00 independently of SunColor+4.
NFS_COPY_DATA(0x008FAE20)
Data_008FAE20 NFS_COPY_NAME(data_008FAE20) = {0,0x3f800000u,
    {0x3f800000u,0x3f800000u,0x3f800000u,0x3f800000u}};
}
#endif
namespace nfs::attrib {
void CopyFogSunColour(float destination[4]) {
    std::memcpy(destination,reinterpret_cast<const unsigned char*>(&copy::data_008FAE20)+4,16);
}
}
