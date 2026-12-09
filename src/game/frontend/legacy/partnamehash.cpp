#include "game/frontend/garage/state_storage.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/frontend/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::frontend {
}  // namespace nfs::frontend



// PartNameHash, EA library unit 03.

namespace nfs::str {
// str/hash.cpp, str/format.cpp, str/copy.cpp -- all three already ours.
unsigned HashFormatted(const char* format, ...);
}  // namespace nfs::str

namespace nfs::sweep37 {

// ---------------------------------------------------------------------------
// Shared shorthands.
// ---------------------------------------------------------------------------

namespace {
const char* Text(unsigned address) {
    return ::nfs::OpaqueAt<const char>(address);
}

void* Object(unsigned address) {
    return ::nfs::OpaqueAt<unsigned char>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x007A71A0 -- the hash of a performance-part name. stdcall, `ret 0x10`.
//
// Two switches over the same seven-way part index, chosen by whether the tier
// argument is zero: the zero side answers with a baked hash (the generic name
// of the part), the other side formats "PD_<PART>_%d_%d" and hashes that.
// Both jump tables were read out of the image, 0x008A7340 and 0x008A735C;
// index above six answers zero in either.
//
// The turbo case of the zero side is written as `neg al; sbb eax,eax;
// and 0xE2CD7DE1; add 0x704A6D50` -- that is a branchless pick between
// 0x704A6D50 (flag clear) and 0x5317EB31 (flag set), the sum wrapping to
// 32 bits.
// ---------------------------------------------------------------------------

unsigned NFS_THISCALL PartNameHash_7a71a0(void* /*self*/, unsigned part, int tier, int step,
                                         unsigned char turbo) {
    if (tier == 0) {
        if (part > 6u) return 0u;
        switch (part) {
        case 0: return 0xe5c1020cu;
        case 1: return 0x927db4fdu;
        case 2: return 0x8c96b853u;
        case 3: return 0x2f525e4fu;
        case 4: return 0xe74dedbbu;
        case 5: return turbo != 0 ? 0x5317eb31u : 0x704a6d50u;
        default: return 0x9a0ef8f9u;
        }
    }

    if (part > 6u) return 0u;
    switch (part) {
    case 0:  // "PD_TIRES_%d_%d"
        return ::nfs::str::HashFormatted(Text(NFS_AT(rdata_008B7434)), tier, step);
    case 1:  // "PD_BRAKES_%d_%d"
        return ::nfs::str::HashFormatted(Text(NFS_AT(rdata_008B7424)), tier, step);
    case 2:  // "PD_CHASSIS_%d_%d"
        return ::nfs::str::HashFormatted(Text(NFS_AT(rdata_008B7410)), tier, step);
    case 3:  // "PD_TRANSMISSION_%d_%d"
        return ::nfs::str::HashFormatted(Text(NFS_AT(rdata_008B73F8)), tier, step);
    case 4: {
        using Query = unsigned char NFS_THISCALL(void*);
        if (::nfs::CodeAt<Query>(0x007a5750u)(Object(NFS_AT(carCustomizationStorage))) != 0 &&
            tier == 4 && step == 3) {
            // "PD_ENGINE_%d_%d_CASTROL"
            return ::nfs::str::HashFormatted(Text(NFS_AT(rdata_008B73E0)), tier, step);
        }
        if (::nfs::CodeAt<Query>(0x007a5770u)(Object(NFS_AT(carCustomizationStorage))) != 0 &&
            (tier == 2 || tier == 4) && step == 1) {
            // "PD_ENGINE_%d_%d_ROTARY"
            return ::nfs::str::HashFormatted(Text(NFS_AT(rdata_008B73C8)), tier, step);
        }
        // "PD_ENGINE_%d_%d"
        return ::nfs::str::HashFormatted(Text(NFS_AT(rdata_008B73B8)), tier, step);
    }
    case 5:
        if (turbo != 0) {  // "PD_TURBO_%d_%d"
            return ::nfs::str::HashFormatted(Text(NFS_AT(rdata_008B73A8)), tier, step);
        }
        // "PD_SUPERCHARGER_%d_%d"
        return ::nfs::str::HashFormatted(Text(NFS_AT(rdata_008B7390)), tier, step);
    default:  // "PD_NITROUS_%d_%d"
        return ::nfs::str::HashFormatted(Text(NFS_AT(rdata_008B737C)), tier, step);
    }
}

}  // namespace nfs::sweep37

NFS_BIND_CODE(0x007a71a0, nfs::sweep37::PartNameHash_7a71a0);
NFS_DIAGNOSTIC_CODE(0x007a71a0, nfs::sweep37::PartNameHash_7a71a0);
