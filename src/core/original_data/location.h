#pragma once

#include "core/original.h"

namespace nfs::copy {

// A template can select the owning object and offset without passing an old
// image address to the native linker. The comparison build uses its own image.
template <auto& Object, unsigned Offset, unsigned ComparisonAddress>
struct Location {
    static constexpr auto Immediate() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return Object + Offset;
#else
        return ComparisonAddress;
#endif
    }

    static __attribute__((always_inline)) inline ::nfs::Address Address() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return reinterpret_cast<::nfs::Address>(Immediate());
#else
        return Immediate();
#endif
    }
};

}  // namespace nfs::copy

#define NFS_COPY_LOCATION(object, ...)                                      \
    ::nfs::copy::Location<::nfs::copy::raw::object, (0u __VA_OPT__(+ (__VA_ARGS__))), \
        (::nfs::copy::at::object __VA_OPT__(+ (__VA_ARGS__)))>{}
