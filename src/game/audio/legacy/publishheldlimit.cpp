#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/effects/sound_channel_limit_storage.h"
#include "game/audio/legacy/class_008a66f8.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// PublishHeldLimit, zMain.obj.

namespace nfs::audio {
namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) + offset);
}

}  // namespace

// 0x006253F0. The limit standing in the run at 0x00911EE4 under the index at
// +0x08, opened right up while the byte at +0x0C is up and shut to nought
// otherwise, and a table laid at +0x00 after it. The original works the choice
// out with `neg`/`sbb`.
void NFS_THISCALL PublishHeldLimit_6253f0(void* self) {
    auto* const obj = static_cast<::nfs::audio::Class_008A66F8*>(self);
    const unsigned limit = obj->field_c != 0u ? 0x7fffu : 0u;
    const unsigned address = reinterpret_cast<unsigned>(SoundChannelLimitWords())
        + obj->field_8 * static_cast<unsigned>(sizeof(unsigned));
    *reinterpret_cast<unsigned*>(address) = limit;
    obj->field_0 = NFS_AT(rdata_008A66F8);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006253f0, nfs::audio::PublishHeldLimit_6253f0);
NFS_DIAGNOSTIC_CODE(0x006253f0, nfs::audio::PublishHeldLimit_6253f0);
