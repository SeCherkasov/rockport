#include "game/audio/curves/range_curve.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::math {
void NFS_THISCALL PublishClampedInterpolation(void* self) {
    static_cast<audio::RangeCurve*>(self)->Recalculate();
}
float NFS_THISCALL Slope_4ba570(void* self) {
    return static_cast<audio::RangeCurve*>(self)->Read();
}
void NFS_THISCALL SetEnd_4ba5b0(void* self, unsigned value) {
    static_cast<audio::RangeCurve*>(self)->SetInput(value);
}
}  // namespace nfs::math

namespace nfs::audio {
float NFS_THISCALL GetValue_4ba590(void* self, unsigned targetWord) {
    return static_cast<RangeCurve*>(self)->Sample(targetWord);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004b0720, nfs::math::PublishClampedInterpolation);
NFS_DIAGNOSTIC_CODE(0x004b0720, nfs::math::PublishClampedInterpolation);
NFS_BIND_CODE(0x004ba570, nfs::math::Slope_4ba570);
NFS_DIAGNOSTIC_CODE(0x004ba570, nfs::math::Slope_4ba570);
NFS_BIND_CODE(0x004ba590, nfs::audio::GetValue_4ba590);
NFS_DIAGNOSTIC_CODE(0x004ba590, nfs::audio::GetValue_4ba590);
NFS_BIND_CODE(0x004ba5b0, nfs::math::SetEnd_4ba5b0);
NFS_DIAGNOSTIC_CODE(0x004ba5b0, nfs::math::SetEnd_4ba5b0);
