#if !defined(__x86_64__)
#include "game/audio/curves/interpolation_line.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
__attribute__((naked, noipa))
void NFS_THISCALL InterpolationLine::Destroy(InterpolationLine*) {
    asm volatile("ret");
}

void* NFS_THISCALL ResetInterpolationLine_4b0280(void* self) {
    return static_cast<InterpolationLine*>(self)->Reset();
}
void NFS_THISCALL Construct_4b02b0(void* self, void* first, void* second,
                                  int milliseconds, void* fourth) {
    static_cast<InterpolationLine*>(self)->Initialize(
        reinterpret_cast<unsigned>(first), reinterpret_cast<unsigned>(second),
        milliseconds, reinterpret_cast<unsigned>(fourth));
}
void NFS_THISCALL Rewind_4b0300(void* self) {
    static_cast<InterpolationLine*>(self)->Rewind();
}
void NFS_THISCALL AdvanceTween_4b0320(void* self, float step) {
    static_cast<InterpolationLine*>(self)->Advance(__builtin_bit_cast(unsigned, step));
}
void NFS_THISCALL PublishTweenTarget_4ba340(void* self, float step, float target) {
    static_cast<InterpolationLine*>(self)->AdvanceTo(
        __builtin_bit_cast(unsigned, step), __builtin_bit_cast(unsigned, target));
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004b02a0, nfs::audio::InterpolationLine::Destroy);
NFS_DIAGNOSTIC_CODE(0x004b02a0, nfs::audio::InterpolationLine::Destroy);
NFS_BIND_CODE(0x004b0280, nfs::audio::ResetInterpolationLine_4b0280);
NFS_DIAGNOSTIC_CODE(0x004b0280, nfs::audio::ResetInterpolationLine_4b0280);
NFS_BIND_CODE(0x004b02b0, nfs::audio::Construct_4b02b0);
NFS_DIAGNOSTIC_CODE(0x004b02b0, nfs::audio::Construct_4b02b0);
NFS_BIND_CODE(0x004b0300, nfs::audio::Rewind_4b0300);
NFS_DIAGNOSTIC_CODE(0x004b0300, nfs::audio::Rewind_4b0300);
NFS_BIND_CODE(0x004b0320, nfs::audio::AdvanceTween_4b0320);
NFS_DIAGNOSTIC_CODE(0x004b0320, nfs::audio::AdvanceTween_4b0320);
NFS_BIND_CODE(0x004ba340, nfs::audio::PublishTweenTarget_4ba340);
NFS_DIAGNOSTIC_CODE(0x004ba340, nfs::audio::PublishTweenTarget_4ba340);

#endif
