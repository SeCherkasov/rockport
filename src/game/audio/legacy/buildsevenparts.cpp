#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/class_008b24e4.h"

// BuildSevenParts, zSpeech.obj.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// 0x00711E30 -- thiscall, one argument, `ret 4`; the sub-object initialiser.
using InitPartFn = void NFS_THISCALL(void* part, int capacity);

}  // namespace

// ---------------------------------------------------------------------------
// 0x00716C50 -- build the seven-part object: clear three words of each part
// and give each its capacity.
//
// thiscall, no stack arguments, `ret`, and the answer is `this` -- eax is
// loaded from esi between the pops, which is what a constructor does and what
// its callers read.
//
// The parts are sixteen bytes apart from +0x00 to +0x60. Each has its words at
// +0x04, +0x08 and +0x0C cleared here and its +0x00 filled by 0x00711E30, whose
// argument is the capacity: 8, 6, 6, 0x14, 0xA, 0xA, 0xA.
//
// The SEH frame is the constructor's own: if one of the seven throws, the ones
// already built are destroyed. Without unwinding there is nothing to record,
// so neither the trylevel word nor the `this` spill is reproduced.
// ---------------------------------------------------------------------------
void* NFS_THISCALL BuildSevenParts_716c50(void* self) {
    // `self` is the part at +0x68 of the Class_008B24E4; the caller hands
    // it on as `this+0x68` (call @007201a8).
    auto* const object = reinterpret_cast<::nfs::audio::Class_008B24E4*>(
        static_cast<unsigned char*>(self) - 0x68);
    At<unsigned>(self, 0x04) = 0u;
    At<unsigned>(self, 0x08) = 0u;
    At<unsigned>(self, 0x0c) = 0u;
    object->field_7c = 0u;
    object->field_80 = 0u;
    object->field_84 = 0u;
    object->field_8c = 0u;
    object->field_90 = 0u;
    object->field_94 = 0u;
    object->field_9c = 0u;
    object->field_a0 = 0u;
    object->field_a4 = 0u;
    object->field_ac = 0u;
    object->field_b0 = 0u;
    object->field_b4 = 0u;
    object->field_bc = 0u;
    object->field_c0 = 0u;
    object->field_c4 = 0u;
    object->field_cc = 0u;
    object->field_d0 = 0u;
    object->field_d4 = 0u;

    unsigned char* base = static_cast<unsigned char*>(self);
    InitPartFn* const init = ::nfs::CodeAt<InitPartFn>(0x00711e30);
    init(base + 0x00, 8);
    init(base + 0x10, 6);
    init(base + 0x20, 6);
    init(base + 0x30, 0x14);
    init(base + 0x40, 0x0a);
    init(base + 0x50, 0x0a);
    init(base + 0x60, 0x0a);
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00716c50, nfs::audio::BuildSevenParts_716c50);
NFS_DIAGNOSTIC_CODE(0x00716c50, nfs::audio::BuildSevenParts_716c50);
