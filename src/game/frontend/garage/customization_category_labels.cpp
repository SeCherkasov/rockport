#include "game/frontend/garage/state_storage.h"
#include "game/frontend/garage/customization_category_labels.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/frontend/garage/performance_upgrade_detail.h"
#include "core/original_data/shared/objects.h"


namespace nfs::frontend::garage {

// 0x007AFDB0 maps the signed customization category/state to its label hash.
unsigned CustomizationCategoryLabels::KeyForState(int state) {
    if (state > 0x201) {
        if (state > 0x301) {
            if (state > 0x606) {
                if (state > 0x802) {
                    return (state == 0x803) ? 0x5692be6bu : 0u;
                }
                if (state == 0x802) {
                    return 0x3c27a989u;
                }
                if (state < 0x702) {
                    return 0u;
                }
                if (state <= 0x70b) {
                    return 0x8a4bfbf2u;
                }
                return (state == 0x801) ? 0xd3a2fbe1u : 0u;
            }
            if (state >= 0x601) {
                return 0xd2cbc510u;
            }
            if (state > 0x307) {
                if (state > 0x506) {
                    return 0u;
                }
                if (state >= 0x501) {
                    return 0xd2cbc510u;
                }
                if (state < 0x402 || state > 0x409) {
                    return 0u;
                }
                return 0xd413e189u;
            }
            if (state == 0x307) {
                return 0xc253ec92u;
            }
            if (state == 0x302) {
                return 0xd413e189u;
            }
            return (state == 0x305) ? 0xd2cbc510u : 0u;
        }
        if (state == 0x301) {
            return 0xd3a2d4d3u;
        }
        switch (state) {
            case 0x202: return 0xd1e77ca1u;
            case 0x203: return 0xb7cbfcceu;
            case 0x204: return 0xc129562bu;
            case 0x205: return 0xd3efbefeu;
            case 0x206: return 0x2884658fu;
            case 0x207: {
                const bool set =
                    ::nfs::frontend::IsInductionOne_7afae0(reinterpret_cast<void*>(NFS_AT(carCustomizationStorage))) != 0u;
                return (set ? 0x70513881u : 0u) + 0x63a51aa2u;
            }
            default: return 0u;
        }
    }
    if (state == 0x201) {
        return 0x2f3ec04du;
    }
    switch (state) {
        case 0x101: return 0x7c50498cu;
        case 0x102: return 0x52012995u;
        case 0x103: return 0x8a4bfbf2u;
        case 0x104: return 0x8a4699e1u;
        case 0x105: return 0x830100f0u;
        default: return 0u;
    }

}
}  // namespace nfs::frontend::garage

NFS_BIND_CODE(0x007afdb0, nfs::frontend::garage::CustomizationCategoryLabels::KeyForState);
NFS_DIAGNOSTIC_CODE(0x007afdb0, nfs::frontend::garage::CustomizationCategoryLabels::KeyForState);
