#pragma once

#include "core/original_data/copy.h"

namespace nfs::copy::raw {
extern unsigned char animationStartupDispatch[] __asm__("animationStartupDispatch");
extern unsigned char scenePropertyDispatch[] __asm__("scenePropertyDispatch");
}  // namespace nfs::copy::raw

namespace nfs::copy::at {
inline constexpr unsigned animationStartupDispatch = 0x008933d8u;
inline constexpr unsigned scenePropertyDispatch = 0x0089371cu;
}  // namespace nfs::copy::at

namespace nfs::anim {

using ScenePropertyDispatch = NfsCodePtr[2];
static_assert(sizeof(ScenePropertyDispatch) == 8);

}  // namespace nfs::anim
