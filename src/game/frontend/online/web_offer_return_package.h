#pragma once

namespace nfs::frontend {

inline constexpr int kWebOfferReturnPackageBytes = 0x20;
using WebOfferReturnPackageName = char[kWebOfferReturnPackageBytes];

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace web_offer_return_detail {
struct PackageNames {
    WebOfferReturnPackageName zeroResponse;
    WebOfferReturnPackageName nonzeroResponse;
};
alignas(8) extern PackageNames packageNames;
}  // namespace web_offer_return_detail
#endif

inline WebOfferReturnPackageName& WebOfferReturnPackage(bool nonzeroResponse) {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return nonzeroResponse ? web_offer_return_detail::packageNames.nonzeroResponse
                           : web_offer_return_detail::packageNames.zeroResponse;
#else
    return *reinterpret_cast<WebOfferReturnPackageName*>(
        nonzeroResponse ? 0x009b4104u : 0x009b40b8u);
#endif
}

}  // namespace nfs::frontend
