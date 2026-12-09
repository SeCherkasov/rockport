#include "game/frontend/garage/customization_cost.h"
#include "game/frontend/map/marker_record_bank.h"

#include <bit>

#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::frontend {
unsigned NFS_THISCALL CountMatches_576f10(void* self, unsigned first,
                                          unsigned second);
}  // namespace nfs::frontend

namespace nfs::frontend::garage {

int CustomizationCost::CategoryForId(unsigned id) {
    const int code = static_cast<int>(id);
    switch (code) {
        case 0x101: return 8;
        case 0x102: return 10;
        case 0x103: return 11;
        case 0x104: return 9;
        case 0x105: return 12;
        case 0x201: return 2;
        case 0x202: return 7;
        case 0x203: return 5;
        case 0x204: return 3;
        case 0x205: return 6;
        case 0x206: return 1;
        case 0x207: return 4;
        case 0x301: return 16;
        case 0x302: return 14;
        case 0x303: return 16;
        case 0x305: return 15;
        case 0x307: return 13;
        default: break;
    }
    if (code >= 0x402 && code <= 0x409) { return 14; }
    if (code >= 0x501 && code <= 0x506) { return 15; }
    if (code >= 0x601 && code <= 0x606) { return 15; }
    if (code >= 0x702 && code <= 0x70b) { return 11; }
    return 0;
}

int CustomizationCost::ForCategory(unsigned id) {
    if (id == 0x801u) {
        unsigned total = static_cast<unsigned>(ForCategory(0x101u));
        total += static_cast<unsigned>(ForCategory(0x102u));
        total += static_cast<unsigned>(ForCategory(0x103u));
        total += static_cast<unsigned>(ForCategory(0x104u));
        total += static_cast<unsigned>(ForCategory(0x105u));
        total += static_cast<unsigned>(ForCategory(0x307u));
        return std::bit_cast<int>(total);
    }
    if (id == 0x802u) {
        unsigned total = static_cast<unsigned>(ForCategory(0x201u));
        total += static_cast<unsigned>(ForCategory(0x202u));
        total += static_cast<unsigned>(ForCategory(0x203u));
        total += static_cast<unsigned>(ForCategory(0x204u));
        total += static_cast<unsigned>(ForCategory(0x205u));
        total += static_cast<unsigned>(ForCategory(0x206u));
        total += static_cast<unsigned>(ForCategory(0x207u));
        return std::bit_cast<int>(total);
    }
    if (id == 0x803u) {
        unsigned total = static_cast<unsigned>(ForCategory(0x301u));
        total += static_cast<unsigned>(ForCategory(0x302u));
        total += static_cast<unsigned>(ForCategory(0x305u));
        return std::bit_cast<int>(total);
    }

    const int category = CategoryForId(id);
    return std::bit_cast<int>(::nfs::frontend::CountMatches_576f10(
        &::nfs::frontend::CareerMarkerRecords(),
        static_cast<unsigned>(category), 0u));
}

}  // namespace nfs::frontend::garage

NFS_BIND_CODE(0x007a57a0, nfs::frontend::garage::CustomizationCost::CategoryForId);
NFS_DIAGNOSTIC_CODE(0x007a57a0, nfs::frontend::garage::CustomizationCost::CategoryForId);
NFS_BIND_CODE(0x007a58d0, nfs::frontend::garage::CustomizationCost::ForCategory);
NFS_DIAGNOSTIC_CODE(0x007a58d0, nfs::frontend::garage::CustomizationCost::ForCategory);
