#pragma once

namespace nfs::render {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
inline constexpr char kWhiteTextureName[] = "WHITE16X16_NOALPHA";
inline constexpr auto kWhiteTextureNameOperand = kWhiteTextureName;
#else
inline constexpr unsigned kWhiteTextureNameOperand = 0x008ae868u;
#endif

inline const char* WhiteTextureName() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return kWhiteTextureName;
#else
    return reinterpret_cast<const char*>(kWhiteTextureNameOperand);
#endif
}

}  // namespace nfs::render
