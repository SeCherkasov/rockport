#include "game/memory/runtime_memory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/legacy/class_008c27a0.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// Slots of the movie codec objects of EA library unit 14 whose
// constructors are in video/codecs.cpp: the table 0x008C27A0 (built at
// 0x007F9A3F) and the table 0x008C27A8 (put back by the constructors at
// 0x007F9FBB and 0x007FA6CA).

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x007F9A44, 32 bytes. Slot 0 of the table 0x008C27A0, the scalar
// deleting destructor: puts the table back at +0 and, with bit 0 of the
// flags, frees the object through 0x00652B00 (cdecl, one word; its answer
// not read). Answers the object. Thiscall, one word, `ret 0x4`.

void* NFS_THISCALL Delete_7f9a44(void* self, unsigned flags) {
    auto* const obj = static_cast<::nfs::video::Class_008C27A0*>(self);
    obj->field_0 = NFS_AT(rdata_008C279C, __builtin_offsetof(::nfs::copy::Rdata_008C279C, field_04));
    if ((flags & 1u) != 0) {
        ::nfs::memory::runtime::Release(self);
    }
    return self;
}

// 0x007F9CE1, 7 bytes. Puts the table 0x008C27A8 back at +0; eax is not
// written. No caller or reference in the image; the table is the one the
// codec constructors in video/codecs.cpp install. Thiscall, no stack words,
// `ret`.
void NFS_THISCALL SetTable_7f9ce1(void* self) {
    At<unsigned>(self, 0x0) = NFS_AT(rdata_008C279C, 0xc);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f9a44, nfs::video::Delete_7f9a44);
NFS_DIAGNOSTIC_CODE(0x007f9a44, nfs::video::Delete_7f9a44);
NFS_BIND_CODE(0x007f9ce1, nfs::video::SetTable_7f9ce1);
NFS_DIAGNOSTIC_CODE(0x007f9ce1, nfs::video::SetTable_7f9ce1);
