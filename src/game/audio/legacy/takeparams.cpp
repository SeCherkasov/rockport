#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/legacy/class_00898c80.h"

// TakeParams, zEAXSound2.obj.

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

// 0x004E55E0, 91 bytes. Takes a parameter block: its words 0, 1, 2 go
// to +0x50..+0x58, word 4 to +0x60, words 5 and 6 through the
// coprocessor (`fld`/`fstp` at 0x004E55F8) to +0x64 and +0x68, word 8 to
// +0x70; the block itself is kept at +0x1C and +0x38 set. Every child of
// the chain at +0x20 (next at +0x4) gets its slot +0x1C, then the object
// its own slot +0x10. Thiscall, `ret 0x4`.
using Take4e55e0PlainFn = void NFS_THISCALL(void* self);

void NFS_THISCALL TakeParams_4e55e0(void* self, void* block) {
    auto* const obj = static_cast<::nfs::audio::Class_00898C80*>(self);
    obj->field_50 = At<unsigned>(block, 0x0);
    obj->field_54 = At<unsigned>(block, 0x4);
    obj->field_58 = At<unsigned>(block, 0x8);
    obj->field_60 = At<unsigned>(block, 0x10);
    obj->field_64 = At<float>(block, 0x14);
    obj->field_68 = At<float>(block, 0x18);
    obj->field_70 = At<unsigned>(block, 0x20);
    obj->field_1c = block;
    obj->field_38 = 1;
    for (void* child = obj->field_20; child != nullptr;
         child = At<void*>(child, 0x4)) {
        Slot<Take4e55e0PlainFn>(child, 0x1c)(child);
    }
    Slot<Take4e55e0PlainFn>(self, 0x10)(self);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x004e55e0, nfs::audio::TakeParams_4e55e0);
NFS_DIAGNOSTIC_CODE(0x004e55e0, nfs::audio::TakeParams_4e55e0);
