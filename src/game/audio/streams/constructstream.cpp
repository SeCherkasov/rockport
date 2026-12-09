#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// ConstructStream, zEAXSound.obj.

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

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004AD000. The word standing at 0x008F815C taken as the head, a limit laid,
// and a byte and a word cleared.
void NFS_THISCALL ConstructStream_4ad000(void* self) {
    At<unsigned>(self, 0x0) = NFS_OBJ(defaultStreamingPriority);
    At<unsigned>(self, 0x4) = 0x7ffffffu;
    At<unsigned char>(self, 0x8) = 0u;
    At<unsigned>(self, 0xc) = 0u;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004ad000, nfs::audio::ConstructStream_4ad000);
NFS_DIAGNOSTIC_CODE(0x004ad000, nfs::audio::ConstructStream_4ad000);
