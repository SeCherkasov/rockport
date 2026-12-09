#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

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

// 0x004A10A0. Eight words of all ones or all zeroes, written out one by one
// exactly as the original writes them.
void NFS_THISCALL FillEightWords_4a10a0(void* self, unsigned char flag) {
    const unsigned value = flag != 0u ? 0xffffffffu : 0u;
    At<unsigned>(self, 0x0) = value;
    At<unsigned>(self, 0x4) = value;
    At<unsigned>(self, 0x8) = value;
    At<unsigned>(self, 0xc) = value;
    At<unsigned>(self, 0x10) = value;
    At<unsigned>(self, 0x14) = value;
    At<unsigned>(self, 0x18) = value;
    At<unsigned>(self, 0x1c) = value;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004a10a0, nfs::audio::FillEightWords_4a10a0);
NFS_DIAGNOSTIC_CODE(0x004a10a0, nfs::audio::FillEightWords_4a10a0);
