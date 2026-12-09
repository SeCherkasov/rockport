#pragma once

namespace nfs::frontend {

extern const char loadingBootPackageText[20] __asm__("loadingBootPackageText");
extern const char primaryLoadingPackageText[16] __asm__("primaryLoadingPackageText");

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern const char* loadingBootPackage __asm__("loadingBootPackage");
extern const char* primaryLoadingPackage __asm__("primaryLoadingPackage");
#endif

inline const char* LoadingBootPackageName() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return loadingBootPackage;
#else
    return *reinterpret_cast<const char**>(0x008F7EE8u);
#endif
}

inline const char*& PrimaryLoadingPackageNameSlot() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return primaryLoadingPackage;
#else
    return *reinterpret_cast<const char**>(0x008F7EECu);
#endif
}

}  // namespace nfs::frontend
