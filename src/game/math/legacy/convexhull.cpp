#if defined(__x86_64__)
#include "game/math/calculation.h"
#include "core/opaque.h"
#include <cstdint>
namespace nfs::math {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline Calculation Wide(float value) { return value; }

// Four words, moved as integers the way the original moves them.
inline void Copy_5cfca0(float* to, const float* from) {
    __builtin_memcpy(to, from, 16u);
}

// The original rounds each `_alloca_probe` block up with `esp + 0x1F`
// masked by ~0x1F.
inline unsigned char* Align32_5cfca0(void* block) {
    return reinterpret_cast<unsigned char*>(
        (reinterpret_cast<std::uintptr_t>(block) + 0x1fu) & ~std::uintptr_t{0x1f});
}

}  // namespace

// 0x005CFCA0, 1386 bytes. An incremental convex hull in the x/z plane of
// `count` four-float points (stride 16), written to `hull`; the answer is
// the number of hull points. cdecl, bare `ret`. Nothing in the image calls
// it.
// - 0x005CFCA0..0x005CFD12: two `_alloca_probe` blocks, (count * 16 +
//   0x22) & ~3 for the scratch ring and (count + 0x1F + 3) & ~3 for the
//   side flags, each aligned up to 32; hull[0] = points[0]. One point
//   answers 1 at once. `count` is unsigned throughout (zero wraps).
// - 0x005CFD18..0x005CFD7C: while the hull has one point, a point further
//   than 0x008A34D8 in squared x/z distance ((dz*dz) + (dx*dx), 0x41 +
//   `jne`: NaN is not further) becomes hull[1]. Running out answers here.
// - 0x005CFD91..0x005D0072 (the first part unrolled by four): for each
//   edge i -> (i + 1) mod n, flag[i] = ((next.z - cur.z) * (p.x - cur.x) -
//   (next.x - cur.x) * (p.z - cur.z)) >= 0x00890968, all wide (0x1 +
//   `jne`: NaN flags 0), counting the zero flags.
// - 0x005D0072..0x005D00BC: no zero flag leaves the hull as it is.
//   Otherwise the visible run starts at the first zero flag after flag[0]
//   when flag[0] is set, at 0 when flag[n-1] is set, and else just past
//   the last set flag found walking down from n-2 (when every flag is zero
//   that walk runs below the flag block in the original too).
// - 0x005D00BC..0x005D014B: the ring is p followed by n - zeros + 1 hull
//   points from (start + zeros), wrapping at n.
// - 0x005D014B..0x005D01DC: hull[0] = p, then each ring point that is
//   further than 0x008A34D8 from the ring point before it (not from the
//   last one kept) is appended; each one that is not shrinks the count.
//   The count may fall back to one here, and the loop stays in this
//   phase.
unsigned ConvexHull_5cfca0(unsigned count, const float* points,
                           float* hull) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> unsigned {
        [[maybe_unused]] auto Wide = [](float value) -> Real { return static_cast<Real>(value); };

        float* const ring = reinterpret_cast<float*>(
            Align32_5cfca0(__builtin_alloca((count * 16u + 0x22u) & ~3u)));
        unsigned char* const flags =
            Align32_5cfca0(__builtin_alloca((count + 0x1fu + 3u) & ~3u));

        Copy_5cfca0(hull, points);
        const float* point = points + 4;
        unsigned remaining = count - 1u;
        unsigned size = 1u;
        if (remaining == 0u) {
            return size;
        }

        while (size == 1u) {
            const Real dx = Wide(point[0]) - hull[0];
            const Real dz = Wide(point[2]) - hull[2];
            if (dz * dz + dx * dx > 1.0e-8f) {
                Copy_5cfca0(hull + 4, point);
                size = 2u;
            }
            point += 4;
            if (--remaining == 0u) {
                return size;
            }
        }

        do {
            unsigned zeros = 0u;
            for (unsigned i = 0u; i < size; ++i) {
                const float* const current = hull + i * 4u;
                const float* const next =
                    i + 1u < size ? hull + (i + 1u) * 4u
                                  : hull + (i + 1u - size) * 4u;
                const Real across = (Wide(next[2]) - current[2]) *
                                           (Wide(point[0]) - current[0]);
                const Real along = (Wide(next[0]) - current[0]) *
                                          (Wide(point[2]) - current[2]);
                const bool inside =
                    across - along >= 0.0f;
                flags[i] = inside ? 1u : 0u;
                if (!inside) {
                    ++zeros;
                }
            }

            if (zeros != 0u) {
                int start;
                if (flags[0] != 0u) {
                    start = 1;
                    // The step goes through a barrier: GCC reads this walk as
                    // strlen, and the original makes no call here.
                    while (flags[start] != 0u) {
                        start = ::nfs::Opaque(start + 1);
                    }
                } else if (flags[size - 1u] != 0u) {
                    start = 0;
                } else {
                    int index = static_cast<int>(size) - 1;
                    do {
                        --index;
                    } while (flags[index] == 0u);
                    start = index + 1;
                }

                unsigned index = static_cast<unsigned>(start) + zeros;
                Copy_5cfca0(ring, point);
                const unsigned copies = size - zeros + 1u;
                float* out = ring + 4;
                const float* from = hull + index * 4u;
                for (unsigned j = 0u; j < copies; ++j) {
                    if (index >= size) {
                        index -= size;
                        from -= size * 4u;
                    }
                    Copy_5cfca0(out, from);
                    out += 4;
                    from += 4;
                    ++index;
                }

                size = copies + 1u;
                Copy_5cfca0(hull, ring);
                unsigned kept = 1u;
                if (size > 1u) {
                    float* to = hull + 4;
                    const float* item = ring + 4;
                    do {
                        const Real dx = Wide(item[-4]) - item[0];
                        const Real dz = Wide(item[-2]) - item[2];
                        if (dz * dz + dx * dx >
                            1.0e-8f) {
                            Copy_5cfca0(to, item);
                            to += 4;
                            ++kept;
                        } else {
                            --size;
                        }
                        item += 4;
                    } while (kept < size);
                }
            }
            point += 4;
        } while (--remaining != 0u);
        return size;
    });
}

}  // namespace nfs::math
#else
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

inline long double Wide(float value) { return value; }

// Four words, moved as integers the way the original moves them.
inline void Copy_5cfca0(float* to, const float* from) {
    __builtin_memcpy(to, from, 16u);
}

// The original rounds each `_alloca_probe` block up with `esp + 0x1F`
// masked by ~0x1F.
inline unsigned char* Align32_5cfca0(void* block) {
    return reinterpret_cast<unsigned char*>(
        (reinterpret_cast<unsigned>(block) + 0x1fu) & ~0x1fu);
}

}  // namespace

// 0x005CFCA0, 1386 bytes. An incremental convex hull in the x/z plane of
// `count` four-float points (stride 16), written to `hull`; the answer is
// the number of hull points. cdecl, bare `ret`. Nothing in the image calls
// it.
// - 0x005CFCA0..0x005CFD12: two `_alloca_probe` blocks, (count * 16 +
//   0x22) & ~3 for the scratch ring and (count + 0x1F + 3) & ~3 for the
//   side flags, each aligned up to 32; hull[0] = points[0]. One point
//   answers 1 at once. `count` is unsigned throughout (zero wraps).
// - 0x005CFD18..0x005CFD7C: while the hull has one point, a point further
//   than 0x008A34D8 in squared x/z distance ((dz*dz) + (dx*dx), 0x41 +
//   `jne`: NaN is not further) becomes hull[1]. Running out answers here.
// - 0x005CFD91..0x005D0072 (the first part unrolled by four): for each
//   edge i -> (i + 1) mod n, flag[i] = ((next.z - cur.z) * (p.x - cur.x) -
//   (next.x - cur.x) * (p.z - cur.z)) >= 0x00890968, all wide (0x1 +
//   `jne`: NaN flags 0), counting the zero flags.
// - 0x005D0072..0x005D00BC: no zero flag leaves the hull as it is.
//   Otherwise the visible run starts at the first zero flag after flag[0]
//   when flag[0] is set, at 0 when flag[n-1] is set, and else just past
//   the last set flag found walking down from n-2 (when every flag is zero
//   that walk runs below the flag block in the original too).
// - 0x005D00BC..0x005D014B: the ring is p followed by n - zeros + 1 hull
//   points from (start + zeros), wrapping at n.
// - 0x005D014B..0x005D01DC: hull[0] = p, then each ring point that is
//   further than 0x008A34D8 from the ring point before it (not from the
//   last one kept) is appended; each one that is not shrinks the count.
//   The count may fall back to one here, and the loop stays in this
//   phase.
unsigned ConvexHull_5cfca0(unsigned count, const float* points,
                           float* hull) {
    float* const ring = reinterpret_cast<float*>(
        Align32_5cfca0(__builtin_alloca((count * 16u + 0x22u) & ~3u)));
    unsigned char* const flags =
        Align32_5cfca0(__builtin_alloca((count + 0x1fu + 3u) & ~3u));

    Copy_5cfca0(hull, points);
    const float* point = points + 4;
    unsigned remaining = count - 1u;
    unsigned size = 1u;
    if (remaining == 0u) {
        return size;
    }

    while (size == 1u) {
        const long double dx = Wide(point[0]) - hull[0];
        const long double dz = Wide(point[2]) - hull[2];
        if (dz * dz + dx * dx > Global<const float>(NFS_AT(rdata_008A34D8))) {
            Copy_5cfca0(hull + 4, point);
            size = 2u;
        }
        point += 4;
        if (--remaining == 0u) {
            return size;
        }
    }

    do {
        unsigned zeros = 0u;
        for (unsigned i = 0u; i < size; ++i) {
            const float* const current = hull + i * 4u;
            const float* const next =
                i + 1u < size ? hull + (i + 1u) * 4u
                              : hull + (i + 1u - size) * 4u;
            const long double across = (Wide(next[2]) - current[2]) *
                                       (Wide(point[0]) - current[0]);
            const long double along = (Wide(next[0]) - current[0]) *
                                      (Wide(point[2]) - current[2]);
            const bool inside =
                across - along >= Global<const float>(NFS_AT(sharedFloatZero));
            flags[i] = inside ? 1u : 0u;
            if (!inside) {
                ++zeros;
            }
        }

        if (zeros != 0u) {
            int start;
            if (flags[0] != 0u) {
                start = 1;
                // The step goes through a barrier: GCC reads this walk as
                // strlen, and the original makes no call here.
                while (flags[start] != 0u) {
                    start = ::nfs::Opaque(start + 1);
                }
            } else if (flags[size - 1u] != 0u) {
                start = 0;
            } else {
                int index = static_cast<int>(size) - 1;
                do {
                    --index;
                } while (flags[index] == 0u);
                start = index + 1;
            }

            unsigned index = static_cast<unsigned>(start) + zeros;
            Copy_5cfca0(ring, point);
            const unsigned copies = size - zeros + 1u;
            float* out = ring + 4;
            const float* from = hull + index * 4u;
            for (unsigned j = 0u; j < copies; ++j) {
                if (index >= size) {
                    index -= size;
                    from -= size * 4u;
                }
                Copy_5cfca0(out, from);
                out += 4;
                from += 4;
                ++index;
            }

            size = copies + 1u;
            Copy_5cfca0(hull, ring);
            unsigned kept = 1u;
            if (size > 1u) {
                float* to = hull + 4;
                const float* item = ring + 4;
                do {
                    const long double dx = Wide(item[-4]) - item[0];
                    const long double dz = Wide(item[-2]) - item[2];
                    if (dz * dz + dx * dx >
                        Global<const float>(NFS_AT(rdata_008A34D8))) {
                        Copy_5cfca0(to, item);
                        to += 4;
                        ++kept;
                    } else {
                        --size;
                    }
                    item += 4;
                } while (kept < size);
            }
        }
        point += 4;
    } while (--remaining != 0u);
    return size;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x005cfca0, nfs::math::ConvexHull_5cfca0);
NFS_DIAGNOSTIC_CODE(0x005cfca0, nfs::math::ConvexHull_5cfca0);

#endif
