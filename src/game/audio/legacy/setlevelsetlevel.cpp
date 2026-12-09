#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::audio {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

}  // namespace

// 0x0082D650, 79 bytes. Sets a channel's level: byte +0x03 = the level
// (a signed byte), slot +0x30 of the device at +0x12C (thiscall, one word)
// gets level * byte +0x02 / 100 (signed, truncating), then halfwords
// +0x18/+0x1A/+0x1C = 0xFFFF and +0x10 = 0. cdecl, `ret`; answers -1,
// which the caller 0x0082ED40 hands on.
using Level82d650Fn = void NFS_THISCALL(void* self, int level);

int SetLevel_82d650(void* record, int level) {
    const signed char narrow = static_cast<signed char>(level);
    At<signed char>(record, 0x3) = narrow;
    const int scaled = narrow * At<signed char>(record, 0x2) / 100;
    void* const device = At<void*>(record, 0x12c);
    Slot<Level82d650Fn>(device, 0x30)(device, scaled);
    At<unsigned short>(record, 0x18) = 0xffffu;
    At<unsigned short>(record, 0x1a) = 0xffffu;
    At<unsigned short>(record, 0x1c) = 0xffffu;
    At<unsigned>(record, 0x10) = 0u;
    return -1;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0082d650, nfs::audio::SetLevel_82d650);
NFS_DIAGNOSTIC_CODE(0x0082d650, nfs::audio::SetLevel_82d650);
