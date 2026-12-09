#include "game/audio/mixer/mixer_lifecycle.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

// CallHandler, EA library unit 20.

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

}  // namespace

// 0x008262BB, 31 bytes. Calls the handler of entry `index` (0x5C bytes
// each, table pointer at 0x009C2520): the cdecl function at +0x44 with the
// context at +0x48; answers its result, or -1 without a handler. cdecl,
// `ret`.
using Handler8262bbFn = int(void* context);

int CallHandler_8262bb(unsigned index) {
    unsigned char* const entry =
        Global<unsigned char*>(NFS_ADDR(MixerWorkingSetState().recordTable)) + index * 0x5cu;
    Handler8262bbFn* const handler = At<Handler8262bbFn*>(entry, 0x44);
    if (handler == nullptr) {
        return -1;
    }
    return handler(At<void*>(entry, 0x48));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x008262bb, nfs::audio::CallHandler_8262bb);
NFS_DIAGNOSTIC_CODE(0x008262bb, nfs::audio::CallHandler_8262bb);
