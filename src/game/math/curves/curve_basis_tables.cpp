#include "game/math/curves/curve_basis_tables.h"
#if !defined(__x86_64__)
#include "core/original_data/copy.h"
#else
#define NFS_COPY_RDATA(address)
#define NFS_COPY_ALIAS(...)
#endif

namespace nfs::math {
// The final coefficient ends in 0x40, the '@' byte of the legacy PAL name.
// Keep the legacy names for the original-data linker and palette relocations.
NFS_COPY_RDATA(0x008A3180)
constinit const CurveBasisTables curveBasisTables = {
    {
        // Bezier
        {{{-1.0f, 3.0f, -3.0f, 1.0f}, {3.0f, -6.0f, 3.0f, 0.0f},
          {-3.0f, 3.0f, 0.0f, 0.0f}, {1.0f, 0.0f, 0.0f, 0.0f}}},
        // Interpolating (kind 1)
        {{{-1.0f, 3.0f, -3.0f, 1.0f}, {2.0f, -5.0f, 4.0f, -1.0f},
          {-1.0f, 0.0f, 1.0f, 0.0f}, {0.0f, 2.0f, 0.0f, 0.0f}}},
        // Bezier derivative
        {{{0.0f, 0.0f, 0.0f, 0.0f}, {-3.0f, 9.0f, -9.0f, 3.0f},
          {6.0f, -12.0f, 6.0f, 0.0f}, {-3.0f, 3.0f, 0.0f, 0.0f}}},
        // Interpolating derivative
        {{{0.0f, 0.0f, 0.0f, 0.0f}, {-3.0f, 6.0f, 3.0f, 0.0f},
          {6.0f, -10.0f, 0.0f, 4.0f}, {-3.0f, 4.0f, 1.0f, 0.0f}}},
        // Bezier second derivative
        {{{0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f},
          {-6.0f, 18.0f, -18.0f, 6.0f}, {6.0f, -12.0f, 6.0f, 0.0f}}},
        // Interpolating second derivative
        {{{0.0f, 0.0f, 0.0f, 0.0f}, {0.0f, 0.0f, 0.0f, 0.0f},
          {-6.0f, 12.0f, 6.0f, 0.0f}, {6.0f, -10.0f, 0.0f, 4.0f}}},
    },
    "PAL60",
    0x004c4150u
};
NFS_COPY_ALIAS(rdata_008A3180, nfs_math_curve_basis, 0);
NFS_COPY_ALIAS(rdata_008A3200, nfs_math_curve_basis, 128);
NFS_COPY_ALIAS(rdata_008A32FF, nfs_math_curve_basis, 383);
} // namespace nfs::math
