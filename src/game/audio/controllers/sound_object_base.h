#pragma once

namespace nfs::audio {

// First word shared by the AudioMemBase family. Other fields belong to the
// concrete sound controller or effect.
struct __attribute__((may_alias)) SoundObjectBase {
    unsigned dispatch;

    void RestoreDispatch();
};
static_assert(sizeof(SoundObjectBase) == 4);

}  // namespace nfs::audio
