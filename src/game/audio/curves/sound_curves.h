#pragma once

#include "game/audio/curves/range_curve.h"

namespace nfs::audio::sound_curves {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
namespace detail {
extern RangeCurve gearbox;
extern RangeCurve roadNoiseGain;
extern RangeCurve bottomOut;
extern RangeCurve weatherGain;
extern RangeCurve roadNoisePitch;
extern RangeCurve tunnelSpeed __asm__("nfs_audio_tunnel_speed_curve");
}  // namespace detail
#endif

__attribute__((always_inline)) inline RangeCurve& Gearbox() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::gearbox;
#else
    return *reinterpret_cast<RangeCurve*>(0x009145b8u);
#endif
}
__attribute__((always_inline)) inline RangeCurve& RoadNoiseGain() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::roadNoiseGain;
#else
    return *reinterpret_cast<RangeCurve*>(0x00914644u);
#endif
}
__attribute__((always_inline)) inline RangeCurve& BottomOut() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::bottomOut;
#else
    return *reinterpret_cast<RangeCurve*>(0x00914730u);
#endif
}
__attribute__((always_inline)) inline RangeCurve& WeatherGain() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::weatherGain;
#else
    return *reinterpret_cast<RangeCurve*>(0x00914788u);
#endif
}
__attribute__((always_inline)) inline RangeCurve& RoadNoisePitch() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::roadNoisePitch;
#else
    return *reinterpret_cast<RangeCurve*>(0x009148dcu);
#endif
}
__attribute__((always_inline)) inline RangeCurve& TunnelSpeed() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return detail::tunnelSpeed;
#else
    return *reinterpret_cast<RangeCurve*>(0x00914900u);
#endif
}

}  // namespace nfs::audio::sound_curves
