#include <cstddef>
#include "game/runtime/exit_registry.h"
#include <cstdint>
#include <type_traits>

#include "core/hook.h"
#include "game/ai/original_data/objects.h"
#include "game/anim/original_data/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/camera/original_data/objects.h"
#include "game/frontend/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "game/runtime/original_data/objects.h"
#include "game/render/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::runtime {

// These values are written when their existing copied initializer slot runs.
// A cell can also be the start of a packed object used through interior aliases;
// only its first four bytes belong to the initializer.
template <auto& Cell, std::uint32_t InitialBits>
struct CopiedStartupWord {
    static void Publish() {
        using Storage = std::remove_reference_t<decltype(Cell)>;
        auto& storage = static_cast<volatile Storage&>(Cell);
        if constexpr (std::is_same_v<Storage, std::uint32_t>) {
            storage = InitialBits;
        } else {
            static_assert(offsetof(Storage, unk_00) == 0);
            static_assert(std::is_same_v<decltype(Storage::unk_00), std::uint32_t>);
            storage.unk_00 = InitialBits;
        }
    }
};

// Aliases use table slot identities because the copied fields have no established
// semantic names. Keep every store in its original position in the startup walk.
using Slot008EA0D4 = CopiedStartupWord<copy::data_0090DAD4, 0x3d7a00fau>;
using Slot008EA0D8 = CopiedStartupWord<copy::data_0090DB40, 0x418311ecu>;
using Slot008EA0DC = CopiedStartupWord<copy::data_0090DB10, 0x3df0f0f1u>;
using Slot008EA0E0 = CopiedStartupWord<copy::data_0090DAD8, 0x41080000u>;
using Slot008EA0E4 = CopiedStartupWord<copy::data_0090DB44, 0x3c480640u>;
using Slot008EA0E8 = CopiedStartupWord<copy::data_0090DB08, 0x42a3d1ecu>;
using Slot008EA0EC = CopiedStartupWord<copy::data_0090DAE8, 0x3bfa00fau>;
using Slot008EA0F0 = CopiedStartupWord<copy::data_0090DB30, 0x430311ecu>;
using Slot008EA0F4 = CopiedStartupWord<copy::data_0090DB14, 0x3c7a00fau>;
using Slot008EA0F8 = CopiedStartupWord<copy::data_0090DB34, 0x428311ecu>;
using Slot008EA0FC = CopiedStartupWord<copy::data_0090DB48, 0x3c000000u>;
using Slot008EA1D4 = CopiedStartupWord<copy::bss_00911134, 0x3d7a00fau>;
using Slot008EA1D8 = CopiedStartupWord<copy::bss_00911180, 0x418311ecu>;
using Slot008EA1DC = CopiedStartupWord<copy::bss_00911138, 0x3df0f0f1u>;
using Slot008EA1E0 = CopiedStartupWord<copy::bss_00911160, 0x41080000u>;
using Slot008EA1E4 = CopiedStartupWord<copy::bss_00911184, 0x3c480640u>;
using Slot008EA1E8 = CopiedStartupWord<copy::bss_009111F8, 0x42a3d1ecu>;
using Slot008EA1EC = CopiedStartupWord<copy::bss_009111E8, 0x3bfa00fau>;
using Slot008EA1F0 = CopiedStartupWord<copy::bss_00911130, 0x430311ecu>;
using Slot008EA1F4 = CopiedStartupWord<copy::bss_00911128, 0x3c7a00fau>;
using Slot008EA1F8 = CopiedStartupWord<copy::bss_0091117C, 0x428311ecu>;
using Slot008EA21C = CopiedStartupWord<copy::bss_00911828, 0x3e088889u>;
using Slot008EA220 = CopiedStartupWord<copy::bss_00911824, 0x3c008081u>;
using Slot008EA224 = CopiedStartupWord<copy::bss_009117F8, 0x38000080u>;
using Slot008EA588 = CopiedStartupWord<copy::bss_00917570, 0x3c000000u>;
using Slot008EA724 = CopiedStartupWord<copy::bss_00925988, 0x3c000000u>;
using Slot008EA738 = CopiedStartupWord<copy::bss_00925AE4, 0x00000001u>;
using Slot008EA748 = CopiedStartupWord<copy::bss_00925AF8, 0x3d7a00fau>;
using Slot008EA74C = CopiedStartupWord<copy::bss_00925E60, 0x418311ecu>;
using Slot008EA750 = CopiedStartupWord<copy::bss_00925A98, 0x3df0f0f1u>;
using Slot008EA754 = CopiedStartupWord<copy::bss_009259AC, 0x41080000u>;
using Slot008EA758 = CopiedStartupWord<copy::bss_00925B18, 0x3c480640u>;
using Slot008EA75C = CopiedStartupWord<copy::bss_00925B24, 0x42a3d1ecu>;
using Slot008EA760 = CopiedStartupWord<copy::bss_009259B8, 0x3bfa00fau>;
using Slot008EA764 = CopiedStartupWord<copy::bss_0092598C, 0x430311ecu>;
using Slot008EA768 = CopiedStartupWord<copy::bss_00925AE0, 0x3c7a00fau>;
using Slot008EA76C = CopiedStartupWord<copy::bss_00925E5C, 0x428311ecu>;
using Slot008EA840 = CopiedStartupWord<copy::bss_0092C4D0, 0x3d7a00fau>;
using Slot008EA844 = CopiedStartupWord<copy::bss_0092C60C, 0x418311ecu>;
using Slot008EA848 = CopiedStartupWord<copy::bss_0092C5C0, 0x3df0f0f1u>;
using Slot008EA84C = CopiedStartupWord<copy::bss_0092C4D4, 0x41080000u>;
using Slot008EA850 = CopiedStartupWord<copy::bss_00926198, 0x3c480640u>;
using Slot008EA854 = CopiedStartupWord<copy::bss_0092C570, 0x42a3d1ecu>;
using Slot008EA858 = CopiedStartupWord<copy::bss_0092C528, 0x3bfa00fau>;
using Slot008EA85C = CopiedStartupWord<copy::bss_009261A8, 0x430311ecu>;
using Slot008EA860 = CopiedStartupWord<copy::bss_0092C574, 0x3c7a00fau>;
using Slot008EA864 = CopiedStartupWord<copy::bss_0092C638, 0x428311ecu>;
using Slot008EAA24 = CopiedStartupWord<copy::bss_00938200, 0x3c000000u>;
using Slot008EAA58 = CopiedStartupWord<copy::bss_0093787C, 0x3d7a00fau>;
using Slot008EAA5C = CopiedStartupWord<copy::bss_009382D0, 0x418311ecu>;
using Slot008EAA60 = CopiedStartupWord<copy::bss_009381FC, 0x3df0f0f1u>;
using Slot008EAA64 = CopiedStartupWord<copy::bss_00937884, 0x41080000u>;
using Slot008EAA68 = CopiedStartupWord<copy::bss_0093780C, 0x3c480640u>;
using Slot008EAA6C = CopiedStartupWord<copy::bss_009381E0, 0x42a3d1ecu>;
using Slot008EAA70 = CopiedStartupWord<copy::bss_009378BC, 0x3bfa00fau>;
using Slot008EAA74 = CopiedStartupWord<copy::bss_00938354, 0x430311ecu>;
using Slot008EAA78 = CopiedStartupWord<copy::bss_009381D0, 0x3c7a00fau>;
using Slot008EAA7C = CopiedStartupWord<copy::bss_009382A8, 0x428311ecu>;
using Slot008EAADC = CopiedStartupWord<copy::bss_00937880, 0x4156930cu>;
using Slot008EAB54 = CopiedStartupWord<copy::bss_00986F68, 0x3c000000u>;
using Slot008EAE78 = CopiedStartupWord<copy::bss_009922F8, 0x3d7a00fau>;
using Slot008EAE7C = CopiedStartupWord<copy::bss_009926D4, 0x418311ecu>;
using Slot008EAE80 = CopiedStartupWord<copy::bss_00992300, 0x3df0f0f1u>;
using Slot008EAE84 = CopiedStartupWord<copy::bss_00992308, 0x41080000u>;
using Slot008EAE88 = CopiedStartupWord<copy::bss_009922FC, 0x3c480640u>;
using Slot008EAE8C = CopiedStartupWord<copy::bss_00992304, 0x42a3d1ecu>;
using Slot008EAE90 = CopiedStartupWord<copy::bss_009926FC, 0x3bfa00fau>;
using Slot008EAE94 = CopiedStartupWord<copy::bss_009922F4, 0x430311ecu>;
using Slot008EAE98 = CopiedStartupWord<copy::bss_00992674, 0x3c7a00fau>;
using Slot008EAE9C = CopiedStartupWord<copy::bss_009926C8, 0x428311ecu>;
using Slot008EAECC = CopiedStartupWord<copy::bss_009AA488, 0x3c000000u>;
using Slot008EAF34 = CopiedStartupWord<copy::bss_009B0F98, 0x3d7a00fau>;
using Slot008EAF38 = CopiedStartupWord<copy::bss_009B2BF0, 0x418311ecu>;
using Slot008EAF3C = CopiedStartupWord<copy::bss_009B27F8, 0x3df0f0f1u>;
using Slot008EAF40 = CopiedStartupWord<copy::bss_009B27F4, 0x41080000u>;
using Slot008EAF44 = CopiedStartupWord<copy::bss_009B3500, 0x3c480640u>;
using Slot008EAF4C = CopiedStartupWord<copy::bss_009B2AD8, 0x3bfa00fau>;
using Slot008EAF50 = CopiedStartupWord<copy::bss_009B2ABC, 0x430311ecu>;
using Slot008EAF54 = CopiedStartupWord<copy::bss_009B0BD4, 0x3c7a00fau>;
using Slot008EAF58 = CopiedStartupWord<copy::bss_009B2AE8, 0x428311ecu>;

namespace {
void FinishReservedFoundationRecord() {}

// Slot 8EA668 publishes only these two words; its original exit action is empty.
__attribute__((force_align_arg_pointer))
int InitializeReservedFoundationRecord() {
    auto& record = static_cast<volatile copy::Bss_0091DDD0&>(copy::bss_0091DDD0);
    record.unk_00 = 0;
    record.unk_10 = 0;
    return ExitRegistry::RegisterAtExit(&FinishReservedFoundationRecord);
}
}  // namespace
}  // namespace nfs::runtime

NFS_BIND_CODE(0x00884840, nfs::runtime::Slot008EA0D4::Publish);
NFS_DIAGNOSTIC_CODE(0x00884840, nfs::runtime::Slot008EA0D4::Publish);
NFS_BIND_CODE(0x00884850, nfs::runtime::Slot008EA0D8::Publish);
NFS_DIAGNOSTIC_CODE(0x00884850, nfs::runtime::Slot008EA0D8::Publish);
NFS_BIND_CODE(0x00884860, nfs::runtime::Slot008EA0DC::Publish);
NFS_DIAGNOSTIC_CODE(0x00884860, nfs::runtime::Slot008EA0DC::Publish);
NFS_BIND_CODE(0x00884870, nfs::runtime::Slot008EA0E0::Publish);
NFS_DIAGNOSTIC_CODE(0x00884870, nfs::runtime::Slot008EA0E0::Publish);
NFS_BIND_CODE(0x00884880, nfs::runtime::Slot008EA0E4::Publish);
NFS_DIAGNOSTIC_CODE(0x00884880, nfs::runtime::Slot008EA0E4::Publish);
NFS_BIND_CODE(0x00884890, nfs::runtime::Slot008EA0E8::Publish);
NFS_DIAGNOSTIC_CODE(0x00884890, nfs::runtime::Slot008EA0E8::Publish);
NFS_BIND_CODE(0x008848a0, nfs::runtime::Slot008EA0EC::Publish);
NFS_DIAGNOSTIC_CODE(0x008848a0, nfs::runtime::Slot008EA0EC::Publish);
NFS_BIND_CODE(0x008848b0, nfs::runtime::Slot008EA0F0::Publish);
NFS_DIAGNOSTIC_CODE(0x008848b0, nfs::runtime::Slot008EA0F0::Publish);
NFS_BIND_CODE(0x008848c0, nfs::runtime::Slot008EA0F4::Publish);
NFS_DIAGNOSTIC_CODE(0x008848c0, nfs::runtime::Slot008EA0F4::Publish);
NFS_BIND_CODE(0x008848d0, nfs::runtime::Slot008EA0F8::Publish);
NFS_DIAGNOSTIC_CODE(0x008848d0, nfs::runtime::Slot008EA0F8::Publish);
NFS_BIND_CODE(0x008848e0, nfs::runtime::Slot008EA0FC::Publish);
NFS_DIAGNOSTIC_CODE(0x008848e0, nfs::runtime::Slot008EA0FC::Publish);
NFS_BIND_CODE(0x00884f40, nfs::runtime::Slot008EA1D4::Publish);
NFS_DIAGNOSTIC_CODE(0x00884f40, nfs::runtime::Slot008EA1D4::Publish);
NFS_BIND_CODE(0x00884f50, nfs::runtime::Slot008EA1D8::Publish);
NFS_DIAGNOSTIC_CODE(0x00884f50, nfs::runtime::Slot008EA1D8::Publish);
NFS_BIND_CODE(0x00884f60, nfs::runtime::Slot008EA1DC::Publish);
NFS_DIAGNOSTIC_CODE(0x00884f60, nfs::runtime::Slot008EA1DC::Publish);
NFS_BIND_CODE(0x00884f70, nfs::runtime::Slot008EA1E0::Publish);
NFS_DIAGNOSTIC_CODE(0x00884f70, nfs::runtime::Slot008EA1E0::Publish);
NFS_BIND_CODE(0x00884f80, nfs::runtime::Slot008EA1E4::Publish);
NFS_DIAGNOSTIC_CODE(0x00884f80, nfs::runtime::Slot008EA1E4::Publish);
NFS_BIND_CODE(0x00884f90, nfs::runtime::Slot008EA1E8::Publish);
NFS_DIAGNOSTIC_CODE(0x00884f90, nfs::runtime::Slot008EA1E8::Publish);
NFS_BIND_CODE(0x00884fa0, nfs::runtime::Slot008EA1EC::Publish);
NFS_DIAGNOSTIC_CODE(0x00884fa0, nfs::runtime::Slot008EA1EC::Publish);
NFS_BIND_CODE(0x00884fb0, nfs::runtime::Slot008EA1F0::Publish);
NFS_DIAGNOSTIC_CODE(0x00884fb0, nfs::runtime::Slot008EA1F0::Publish);
NFS_BIND_CODE(0x00884fc0, nfs::runtime::Slot008EA1F4::Publish);
NFS_DIAGNOSTIC_CODE(0x00884fc0, nfs::runtime::Slot008EA1F4::Publish);
NFS_BIND_CODE(0x00884fd0, nfs::runtime::Slot008EA1F8::Publish);
NFS_DIAGNOSTIC_CODE(0x00884fd0, nfs::runtime::Slot008EA1F8::Publish);
NFS_BIND_CODE(0x00885270, nfs::runtime::Slot008EA21C::Publish);
NFS_DIAGNOSTIC_CODE(0x00885270, nfs::runtime::Slot008EA21C::Publish);
NFS_BIND_CODE(0x00885280, nfs::runtime::Slot008EA220::Publish);
NFS_DIAGNOSTIC_CODE(0x00885280, nfs::runtime::Slot008EA220::Publish);
NFS_BIND_CODE(0x00885290, nfs::runtime::Slot008EA224::Publish);
NFS_DIAGNOSTIC_CODE(0x00885290, nfs::runtime::Slot008EA224::Publish);
NFS_BIND_CODE(0x008860c0, nfs::runtime::Slot008EA588::Publish);
NFS_DIAGNOSTIC_CODE(0x008860c0, nfs::runtime::Slot008EA588::Publish);
NFS_BIND_CODE(0x00886be0, nfs::runtime::Slot008EA724::Publish);
NFS_DIAGNOSTIC_CODE(0x00886be0, nfs::runtime::Slot008EA724::Publish);
NFS_BIND_CODE(0x00886c60, nfs::runtime::Slot008EA738::Publish);
NFS_DIAGNOSTIC_CODE(0x00886c60, nfs::runtime::Slot008EA738::Publish);
NFS_BIND_CODE(0x00886cd0, nfs::runtime::Slot008EA748::Publish);
NFS_DIAGNOSTIC_CODE(0x00886cd0, nfs::runtime::Slot008EA748::Publish);
NFS_BIND_CODE(0x00886ce0, nfs::runtime::Slot008EA74C::Publish);
NFS_DIAGNOSTIC_CODE(0x00886ce0, nfs::runtime::Slot008EA74C::Publish);
NFS_BIND_CODE(0x00886cf0, nfs::runtime::Slot008EA750::Publish);
NFS_DIAGNOSTIC_CODE(0x00886cf0, nfs::runtime::Slot008EA750::Publish);
NFS_BIND_CODE(0x00886d00, nfs::runtime::Slot008EA754::Publish);
NFS_DIAGNOSTIC_CODE(0x00886d00, nfs::runtime::Slot008EA754::Publish);
NFS_BIND_CODE(0x00886d10, nfs::runtime::Slot008EA758::Publish);
NFS_DIAGNOSTIC_CODE(0x00886d10, nfs::runtime::Slot008EA758::Publish);
NFS_BIND_CODE(0x00886d20, nfs::runtime::Slot008EA75C::Publish);
NFS_DIAGNOSTIC_CODE(0x00886d20, nfs::runtime::Slot008EA75C::Publish);
NFS_BIND_CODE(0x00886d30, nfs::runtime::Slot008EA760::Publish);
NFS_DIAGNOSTIC_CODE(0x00886d30, nfs::runtime::Slot008EA760::Publish);
NFS_BIND_CODE(0x00886d40, nfs::runtime::Slot008EA764::Publish);
NFS_DIAGNOSTIC_CODE(0x00886d40, nfs::runtime::Slot008EA764::Publish);
NFS_BIND_CODE(0x00886d50, nfs::runtime::Slot008EA768::Publish);
NFS_DIAGNOSTIC_CODE(0x00886d50, nfs::runtime::Slot008EA768::Publish);
NFS_BIND_CODE(0x00886d60, nfs::runtime::Slot008EA76C::Publish);
NFS_DIAGNOSTIC_CODE(0x00886d60, nfs::runtime::Slot008EA76C::Publish);
NFS_BIND_CODE(0x00887350, nfs::runtime::Slot008EA840::Publish);
NFS_DIAGNOSTIC_CODE(0x00887350, nfs::runtime::Slot008EA840::Publish);
NFS_BIND_CODE(0x00887360, nfs::runtime::Slot008EA844::Publish);
NFS_DIAGNOSTIC_CODE(0x00887360, nfs::runtime::Slot008EA844::Publish);
NFS_BIND_CODE(0x00887370, nfs::runtime::Slot008EA848::Publish);
NFS_DIAGNOSTIC_CODE(0x00887370, nfs::runtime::Slot008EA848::Publish);
NFS_BIND_CODE(0x00887380, nfs::runtime::Slot008EA84C::Publish);
NFS_DIAGNOSTIC_CODE(0x00887380, nfs::runtime::Slot008EA84C::Publish);
NFS_BIND_CODE(0x00887390, nfs::runtime::Slot008EA850::Publish);
NFS_DIAGNOSTIC_CODE(0x00887390, nfs::runtime::Slot008EA850::Publish);
NFS_BIND_CODE(0x008873a0, nfs::runtime::Slot008EA854::Publish);
NFS_DIAGNOSTIC_CODE(0x008873a0, nfs::runtime::Slot008EA854::Publish);
NFS_BIND_CODE(0x008873b0, nfs::runtime::Slot008EA858::Publish);
NFS_DIAGNOSTIC_CODE(0x008873b0, nfs::runtime::Slot008EA858::Publish);
NFS_BIND_CODE(0x008873c0, nfs::runtime::Slot008EA85C::Publish);
NFS_DIAGNOSTIC_CODE(0x008873c0, nfs::runtime::Slot008EA85C::Publish);
NFS_BIND_CODE(0x008873d0, nfs::runtime::Slot008EA860::Publish);
NFS_DIAGNOSTIC_CODE(0x008873d0, nfs::runtime::Slot008EA860::Publish);
NFS_BIND_CODE(0x008873e0, nfs::runtime::Slot008EA864::Publish);
NFS_DIAGNOSTIC_CODE(0x008873e0, nfs::runtime::Slot008EA864::Publish);
NFS_BIND_CODE(0x00887dc0, nfs::runtime::Slot008EAA24::Publish);
NFS_DIAGNOSTIC_CODE(0x00887dc0, nfs::runtime::Slot008EAA24::Publish);
NFS_BIND_CODE(0x00887f40, nfs::runtime::Slot008EAA58::Publish);
NFS_DIAGNOSTIC_CODE(0x00887f40, nfs::runtime::Slot008EAA58::Publish);
NFS_BIND_CODE(0x00887f50, nfs::runtime::Slot008EAA5C::Publish);
NFS_DIAGNOSTIC_CODE(0x00887f50, nfs::runtime::Slot008EAA5C::Publish);
NFS_BIND_CODE(0x00887f60, nfs::runtime::Slot008EAA60::Publish);
NFS_DIAGNOSTIC_CODE(0x00887f60, nfs::runtime::Slot008EAA60::Publish);
NFS_BIND_CODE(0x00887f70, nfs::runtime::Slot008EAA64::Publish);
NFS_DIAGNOSTIC_CODE(0x00887f70, nfs::runtime::Slot008EAA64::Publish);
NFS_BIND_CODE(0x00887f80, nfs::runtime::Slot008EAA68::Publish);
NFS_DIAGNOSTIC_CODE(0x00887f80, nfs::runtime::Slot008EAA68::Publish);
NFS_BIND_CODE(0x00887f90, nfs::runtime::Slot008EAA6C::Publish);
NFS_DIAGNOSTIC_CODE(0x00887f90, nfs::runtime::Slot008EAA6C::Publish);
NFS_BIND_CODE(0x00887fa0, nfs::runtime::Slot008EAA70::Publish);
NFS_DIAGNOSTIC_CODE(0x00887fa0, nfs::runtime::Slot008EAA70::Publish);
NFS_BIND_CODE(0x00887fb0, nfs::runtime::Slot008EAA74::Publish);
NFS_DIAGNOSTIC_CODE(0x00887fb0, nfs::runtime::Slot008EAA74::Publish);
NFS_BIND_CODE(0x00887fc0, nfs::runtime::Slot008EAA78::Publish);
NFS_DIAGNOSTIC_CODE(0x00887fc0, nfs::runtime::Slot008EAA78::Publish);
NFS_BIND_CODE(0x00887fd0, nfs::runtime::Slot008EAA7C::Publish);
NFS_DIAGNOSTIC_CODE(0x00887fd0, nfs::runtime::Slot008EAA7C::Publish);
NFS_BIND_CODE(0x00888530, nfs::runtime::Slot008EAADC::Publish);
NFS_DIAGNOSTIC_CODE(0x00888530, nfs::runtime::Slot008EAADC::Publish);
NFS_BIND_CODE(0x00888bd0, nfs::runtime::Slot008EAB54::Publish);
NFS_DIAGNOSTIC_CODE(0x00888bd0, nfs::runtime::Slot008EAB54::Publish);
NFS_BIND_CODE(0x00889bb0, nfs::runtime::Slot008EAE78::Publish);
NFS_DIAGNOSTIC_CODE(0x00889bb0, nfs::runtime::Slot008EAE78::Publish);
NFS_BIND_CODE(0x00889bc0, nfs::runtime::Slot008EAE7C::Publish);
NFS_DIAGNOSTIC_CODE(0x00889bc0, nfs::runtime::Slot008EAE7C::Publish);
NFS_BIND_CODE(0x00889bd0, nfs::runtime::Slot008EAE80::Publish);
NFS_DIAGNOSTIC_CODE(0x00889bd0, nfs::runtime::Slot008EAE80::Publish);
NFS_BIND_CODE(0x00889be0, nfs::runtime::Slot008EAE84::Publish);
NFS_DIAGNOSTIC_CODE(0x00889be0, nfs::runtime::Slot008EAE84::Publish);
NFS_BIND_CODE(0x00889bf0, nfs::runtime::Slot008EAE88::Publish);
NFS_DIAGNOSTIC_CODE(0x00889bf0, nfs::runtime::Slot008EAE88::Publish);
NFS_BIND_CODE(0x00889c00, nfs::runtime::Slot008EAE8C::Publish);
NFS_DIAGNOSTIC_CODE(0x00889c00, nfs::runtime::Slot008EAE8C::Publish);
NFS_BIND_CODE(0x00889c10, nfs::runtime::Slot008EAE90::Publish);
NFS_DIAGNOSTIC_CODE(0x00889c10, nfs::runtime::Slot008EAE90::Publish);
NFS_BIND_CODE(0x00889c20, nfs::runtime::Slot008EAE94::Publish);
NFS_DIAGNOSTIC_CODE(0x00889c20, nfs::runtime::Slot008EAE94::Publish);
NFS_BIND_CODE(0x00889c30, nfs::runtime::Slot008EAE98::Publish);
NFS_DIAGNOSTIC_CODE(0x00889c30, nfs::runtime::Slot008EAE98::Publish);
NFS_BIND_CODE(0x00889c40, nfs::runtime::Slot008EAE9C::Publish);
NFS_DIAGNOSTIC_CODE(0x00889c40, nfs::runtime::Slot008EAE9C::Publish);
NFS_BIND_CODE(0x00889dc0, nfs::runtime::Slot008EAECC::Publish);
NFS_DIAGNOSTIC_CODE(0x00889dc0, nfs::runtime::Slot008EAECC::Publish);
NFS_BIND_CODE(0x0088b3d0, nfs::runtime::Slot008EAF34::Publish);
NFS_DIAGNOSTIC_CODE(0x0088b3d0, nfs::runtime::Slot008EAF34::Publish);
NFS_BIND_CODE(0x0088b3e0, nfs::runtime::Slot008EAF38::Publish);
NFS_DIAGNOSTIC_CODE(0x0088b3e0, nfs::runtime::Slot008EAF38::Publish);
NFS_BIND_CODE(0x0088b3f0, nfs::runtime::Slot008EAF3C::Publish);
NFS_DIAGNOSTIC_CODE(0x0088b3f0, nfs::runtime::Slot008EAF3C::Publish);
NFS_BIND_CODE(0x0088b400, nfs::runtime::Slot008EAF40::Publish);
NFS_DIAGNOSTIC_CODE(0x0088b400, nfs::runtime::Slot008EAF40::Publish);
NFS_BIND_CODE(0x0088b410, nfs::runtime::Slot008EAF44::Publish);
NFS_DIAGNOSTIC_CODE(0x0088b410, nfs::runtime::Slot008EAF44::Publish);
NFS_BIND_CODE(0x0088b430, nfs::runtime::Slot008EAF4C::Publish);
NFS_DIAGNOSTIC_CODE(0x0088b430, nfs::runtime::Slot008EAF4C::Publish);
NFS_BIND_CODE(0x0088b440, nfs::runtime::Slot008EAF50::Publish);
NFS_DIAGNOSTIC_CODE(0x0088b440, nfs::runtime::Slot008EAF50::Publish);
NFS_BIND_CODE(0x0088b450, nfs::runtime::Slot008EAF54::Publish);
NFS_DIAGNOSTIC_CODE(0x0088b450, nfs::runtime::Slot008EAF54::Publish);
NFS_BIND_CODE(0x0088b460, nfs::runtime::Slot008EAF58::Publish);
NFS_DIAGNOSTIC_CODE(0x0088b460, nfs::runtime::Slot008EAF58::Publish);

NFS_BIND_CODE(0x00886820, nfs::runtime::InitializeReservedFoundationRecord);
NFS_DIAGNOSTIC_CODE(0x00886820, nfs::runtime::InitializeReservedFoundationRecord);
