#pragma once

namespace nfs::text {

namespace detail {
inline constexpr char kIntegerWithSuffixFormat[] = "%d%s";
inline constexpr char kSpacedPercentSuffix[] = " %";
inline constexpr char kPercentSuffix[] = "%";
}  // namespace detail

// Comparison code still reads the same three strings from the retail image.
inline const char* IntegerWithSuffixFormat() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::kIntegerWithSuffixFormat;
#else
    return reinterpret_cast<const char*>(0x0089CEE4u);
#endif
}

inline const char* SpacedPercentSuffix() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::kSpacedPercentSuffix;
#else
    return reinterpret_cast<const char*>(0x0089CEECu);
#endif
}

inline const char* PercentSuffix() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::kPercentSuffix;
#else
    return reinterpret_cast<const char*>(0x0089CEF0u);
#endif
}

}  // namespace nfs::text
