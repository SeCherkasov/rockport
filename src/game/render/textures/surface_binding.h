#pragma once
#include <cstddef>

namespace nfs::render {

// Binary layout shared by target construction, selection and scene views.
struct __attribute__((may_alias)) SurfaceBinding {
    int index;
    int kind;
    void* colour;
    void* depth;
    int unk_10;
    int width;
    int height;
};
static_assert(sizeof(SurfaceBinding) == 0x1c);
static_assert(offsetof(SurfaceBinding, colour) == 8);
static_assert(offsetof(SurfaceBinding, depth) == 0xc);
static_assert(offsetof(SurfaceBinding, width) == 0x14);
static_assert(offsetof(SurfaceBinding, height) == 0x18);

namespace detail {
inline constexpr unsigned kSurfaceBindingCount = 11;
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SurfaceBinding surfaceBindings[kSurfaceBindingCount];
#endif
}  // namespace detail

class SurfaceBindings final {
public:
    static constexpr unsigned kCount = detail::kSurfaceBindingCount;

    static SurfaceBinding* Data() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
        return detail::surfaceBindings;
#else
        return reinterpret_cast<SurfaceBinding*>(0x0093dab8u);
#endif
    }

    static SurfaceBinding& At(unsigned index) { return Data()[index]; }
    static SurfaceBinding& Backbuffer() { return At(0); }
    static const volatile SurfaceBinding& ReadBackbuffer() { return Backbuffer(); }
    static SurfaceBinding& RearView() { return At(3); }

    // The native index entries use wrapping 32-bit address arithmetic.
    static SurfaceBinding* AddressFromRawIndex(unsigned index) {
        return reinterpret_cast<SurfaceBinding*>(
            reinterpret_cast<unsigned>(Data()) + index * sizeof(SurfaceBinding));
    }
};

}  // namespace nfs::render
