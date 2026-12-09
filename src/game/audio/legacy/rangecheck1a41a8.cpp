#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/soundai.h"

// RangeCheck1A4_1A8, zSpeech.obj.

namespace nfs::sweep03 {

namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) + offset);
}
}  // namespace

// 0x00701170
bool NFS_THISCALL RangeCheck1A4_1A8(void* self) {
    auto* const soundai = static_cast<::nfs::audio::SoundAI*>(self);
    int v = soundai->field_1a8;
    if (v <= 0 || v >= 0x51) return false;
    return soundai->field_1a4 > 0u;
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x00701170, nfs::sweep03::RangeCheck1A4_1A8);
NFS_DIAGNOSTIC_CODE(0x00701170, nfs::sweep03::RangeCheck1A4_1A8);
