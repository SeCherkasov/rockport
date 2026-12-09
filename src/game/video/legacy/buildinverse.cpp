#include "core/hook.h"
#include "game/video/vp6/vp6_scan_tables.h"

#include <cstddef>

namespace nfs::video {
namespace vp6_scan {
namespace {

struct __attribute__((may_alias)) DecoderScanState {
    std::byte prefix[0x13c];
    const std::uint32_t* coefficientScan;
    std::uint8_t inverseOrder[kCoefficientCount];
};
static_assert(offsetof(DecoderScanState, coefficientScan) == 0x13c);
static_assert(offsetof(DecoderScanState, inverseOrder) == 0x140);

}  // namespace

void BuildInverse(void* state, const std::uint32_t (&coefficientScan)[kCoefficientCount]) {
    auto& scan = *static_cast<DecoderScanState*>(state);
    scan.coefficientScan = coefficientScan;
    for (unsigned i = 0; i < kCoefficientCount; ++i) {
        const auto slot = coefficientScan[inverseInputOrder[i]];
        scan.inverseOrder[slot] = static_cast<std::uint8_t>(i);
    }
}

}  // namespace vp6_scan

// Native cdecl entry 0x00806A02.
void BuildInverse_806a02(void* state) {
    vp6_scan::BuildInverse(state, vp6_scan::primaryCoefficientScan);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00806a02, nfs::video::BuildInverse_806a02);
NFS_DIAGNOSTIC_CODE(0x00806a02, nfs::video::BuildInverse_806a02);
