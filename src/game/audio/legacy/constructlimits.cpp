#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// ConstructLimits, zEAXSound.obj.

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

// 0x004ABF70. Two limits laid and four words cleared.
void NFS_THISCALL ConstructLimits_4abf70(void* self) {
    At<unsigned>(self, 0x4) = 0x7fffu;
    At<unsigned>(self, 0x8) = 0x1000u;
    At<unsigned>(self, 0x0) = 0u;
    At<unsigned>(self, 0xc) = 0u;
    At<unsigned>(self, 0x10) = 0u;
    At<unsigned>(self, 0x14) = 0u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004abf70, nfs::audio::ConstructLimits_4abf70);
NFS_DIAGNOSTIC_CODE(0x004abf70, nfs::audio::ConstructLimits_4abf70);
