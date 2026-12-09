#pragma once

#include <array>
#include <cstddef>

namespace nfs::anim {

struct TollboothArmNames {
    char arm4[20];
    char arm3[20];
    char arm2[20];
    char arm1[20];
};

static_assert(sizeof(TollboothArmNames) == 0x50);
static_assert(offsetof(TollboothArmNames, arm3) == 0x14);
static_assert(offsetof(TollboothArmNames, arm2) == 0x28);
static_assert(offsetof(TollboothArmNames, arm1) == 0x3C);

extern const TollboothArmNames anim_tollbooth_arm_names __asm__("anim_tollbooth_arm_names");

inline std::array<const char*, 4> TollboothArmsInAnimationOrder() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    const auto& names = *reinterpret_cast<const TollboothArmNames*>(0x0089373Cu);
#else
    const auto& names = anim_tollbooth_arm_names;
#endif
    return {names.arm1, names.arm2, names.arm3, names.arm4};
}

}  // namespace nfs::anim
