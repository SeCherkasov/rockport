#include "game/audio/registry/audio_group_registry.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"




// LoadQuiet, EA library unit 22.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x00830CF0, 76 bytes. Loads by key with the device quiet: with no
// device at 0x009C29A8 answers -8; otherwise its slot +0x30 (thiscall,
// none) gives the current setting, slot +0x2C (thiscall, one word) sets 0,
// 0x00830C90 loads and slot +0x2C restores the setting; the device word
// is re-read before every call. cdecl, `ret`; answers the load.
using Get830cf0Fn = int NFS_THISCALL(void* self);
using Set830cf0Fn = void NFS_THISCALL(void* self, int value);

int LoadQuiet_830cf0(unsigned key, int which) {
    void* const device = NFS_OBJ(bss_009C29A8);
    if (device == nullptr) {
        return -8;
    }
    const int saved = Slot<Get830cf0Fn>(device, 0x30)(device);
    void* const second = NFS_OBJ(bss_009C29A8);
    Slot<Set830cf0Fn>(second, 0x2c)(second, 0);
    const int loaded = AudioGroupRegistry::LoadByKey(key, which);
    void* const third = NFS_OBJ(bss_009C29A8);
    Slot<Set830cf0Fn>(third, 0x2c)(third, saved);
    return loaded;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00830cf0, nfs::audio::LoadQuiet_830cf0);
NFS_DIAGNOSTIC_CODE(0x00830cf0, nfs::audio::LoadQuiet_830cf0);
