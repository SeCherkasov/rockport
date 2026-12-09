#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"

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

// 0x0081F2F1, 35 bytes. Calls the handler of entry `index` (0x88 bytes
// each, table pointer at 0x009C2014): the cdecl function at +0x78 with the
// context at +0x60 and the second word. Without a handler eax keeps the
// entry address, and the caller 0x0081A10A passes eax on, so that is
// answered too. cdecl, `ret`.
using Handler81f2f1Fn = unsigned(void* context, unsigned value);

unsigned CallHandler_81f2f1(unsigned index, unsigned value) {
    unsigned char* const entry =
        Global<unsigned char*>(NFS_AT(bss_009C2014)) + index * 0x88u;
    Handler81f2f1Fn* const handler = At<Handler81f2f1Fn*>(entry, 0x78);
    if (handler == nullptr) {
        return reinterpret_cast<unsigned>(entry);
    }
    return handler(At<void*>(entry, 0x60), value);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0081f2f1, nfs::audio::CallHandler_81f2f1);
NFS_DIAGNOSTIC_CODE(0x0081f2f1, nfs::audio::CallHandler_81f2f1);
