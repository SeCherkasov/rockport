#include "game/attrib/collections/collection_handle.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::sweep05 {
}  // namespace nfs::sweep05



// AlignedSize, ApplyToScene, Construct, Get and others, zEAXSound.obj.

namespace nfs::anim {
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

// Slots +0x4 (count) and +0xC (item) of the object at +0x14: thiscall.
using Count445420Fn = int NFS_THISCALL(void* self);
using Item445420Fn = void* NFS_THISCALL(void* self, int index);

// 0x00445420, 37 bytes. Item `index` of the object at +0x14 through its
// slot +0xC, or null when `index` is not below its count (slot +0x4,
// signed `jl`). The first stack word is never read. Thiscall, `ret 0x8`.
void* NFS_THISCALL Item_445420(void* self, unsigned unused, int index) {
    static_cast<void>(unused);
    void* const object = At<void*>(self, 0x14u);
    if (index >= Slot<Count445420Fn>(object, 0x4u)(object)) {
        return nullptr;
    }
    return Slot<Item445420Fn>(object, 0xcu)(object, index);
}

}  // namespace nfs::anim

namespace nfs::anim {
// Slots +0x28 and +0x24 of the object's table: thiscall, bare `ret`, the
// answer in st(0). Declared wide so the value is taken as it stands.
using Time446450Fn = long double NFS_THISCALL(void* self);

// 0x00446450, 43 bytes. 1 when the value of slot +0x24 (wide) is below
// that of slot +0x28 (rounded to float by `fstp DWORD` at 0x00446459),
// else 0: `fcomp` then mask 0x5 with `jp` at 0x0044646E, so unordered
// answers 0. Thiscall, bare `ret`.
int NFS_THISCALL IsBefore_446450(void* self) {
    volatile float limit = Slot<Time446450Fn>(self, 0x28u)(self);
    const long double value = Slot<Time446450Fn>(self, 0x24u)(self);
    return value < limit ? 1 : 0;
}

}  // namespace nfs::anim

namespace nfs::anim {
namespace {using SizeFn_495cb0 = unsigned NFS_THISCALL(void* self);

}  // namespace

// 0x00495CB0, 21 bytes. Size of 0x00495C40 plus twice byte +0x11 plus
// three, rounded down to a word. Thiscall, no stack words, `ret`.
unsigned NFS_THISCALL AlignedSize_495cb0(void* self) {
    const unsigned size = ::nfs::CodeAt<SizeFn_495cb0>(0x00495c40u)(self);
    return (size + At<unsigned char>(self, 0x11u) * 2u + 3u) & 0xfffffffcu;
}

}  // namespace nfs::anim

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x004AAB40, 22 bytes. One when the word at +0x00 is below the
// argument's first word (signed, `setl`). Thiscall, one stack word,
// `ret 0x4`.
unsigned NFS_THISCALL Less_4aab40(void* self, void* other) {
    return At<int>(self, 0x0u) < At<int>(other, 0x0u) ? 1u : 0u;
}

}  // namespace nfs::audio

namespace nfs::audio {
namespace {
unsigned char* Bytes_4a05a0(void* base, unsigned offset) {
    return static_cast<unsigned char*>(base) + offset;
}

}  // namespace

// 0x004AAF50, 16 bytes. Releases the reference at +0x34 (0x0045A8A0,
// tail jump) when its collection word +0x3C is set. Thiscall, no stack
// words.
void NFS_THISCALL Release_4aaf50(void* self) {
    if (At<void*>(self, 0x3cu) != nullptr) {
        reinterpret_cast<::nfs::attrib::CollectionRef*>(Bytes_4a05a0(self, 0x34u))->Release();
    }
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004AAFE0, 17 bytes. Stores word +0x04 of the object at +0x08 through
// the argument; al is one and the upper bytes of eax are those of the
// object pointer (`mov eax,[ecx+0x8]` .. `mov al,0x1`). Thiscall, one
// stack word, `ret 0x4`.
unsigned NFS_THISCALL Get_4aafe0(void* self, unsigned* out) {
    void* const inner = At<void*>(self, 0x8u);
    *out = At<unsigned>(inner, 0x4u);
    return (reinterpret_cast<unsigned>(inner) & 0xffffff00u) | 1u;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004AB110, 22 bytes. Constructor: +0x00 = 0x108, +0x04 and the half
// words +0x08/+0x0A cleared. Thiscall, no stack words, `ret`, answers
// this.
void* NFS_THISCALL Construct_4ab110(void* self) {
    At<unsigned>(self, 0x0u) = 0x108u;
    At<unsigned>(self, 0x4u) = 0u;
    At<unsigned short>(self, 0x8u) = 0;
    At<unsigned short>(self, 0xau) = 0;
    return self;
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004AB940, 20 bytes. al is one when the word of record `index` at
// (index+3)*0x44 is set; the upper bytes of eax are those of the offset.
// Thiscall, one stack word, `ret 0x4`.
unsigned NFS_THISCALL HasRecord_4ab940(void* self, unsigned index) {
    const unsigned offset = (index + 3u) * 0x44u;
    return (offset & 0xffffff00u) |
           (At<unsigned>(self, offset) != 0u ? 1u : 0u);
}

}  // namespace nfs::audio

namespace nfs::audio {
// 0x004AB960, 18 bytes. Byte +0xFC of record `index` (stride 0x44),
// zero-extended. Thiscall, one stack word, `ret 0x4`.
unsigned NFS_THISCALL RecordByte_4ab960(void* self, unsigned index) {
    return At<unsigned char>(self, index * 0x44u + 0xfcu);
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00445420, nfs::anim::Item_445420);
NFS_DIAGNOSTIC_CODE(0x00445420, nfs::anim::Item_445420);
NFS_BIND_CODE(0x00446450, nfs::anim::IsBefore_446450);
NFS_DIAGNOSTIC_CODE(0x00446450, nfs::anim::IsBefore_446450);
NFS_BIND_CODE(0x00495cb0, nfs::anim::AlignedSize_495cb0);
NFS_DIAGNOSTIC_CODE(0x00495cb0, nfs::anim::AlignedSize_495cb0);
NFS_BIND_CODE(0x004aab40, nfs::audio::Less_4aab40);
NFS_DIAGNOSTIC_CODE(0x004aab40, nfs::audio::Less_4aab40);
NFS_BIND_CODE(0x004aaf50, nfs::audio::Release_4aaf50);
NFS_DIAGNOSTIC_CODE(0x004aaf50, nfs::audio::Release_4aaf50);
NFS_BIND_CODE(0x004aafe0, nfs::audio::Get_4aafe0);
NFS_DIAGNOSTIC_CODE(0x004aafe0, nfs::audio::Get_4aafe0);
NFS_BIND_CODE(0x004ab110, nfs::audio::Construct_4ab110);
NFS_DIAGNOSTIC_CODE(0x004ab110, nfs::audio::Construct_4ab110);
NFS_BIND_CODE(0x004ab940, nfs::audio::HasRecord_4ab940);
NFS_DIAGNOSTIC_CODE(0x004ab940, nfs::audio::HasRecord_4ab940);
NFS_BIND_CODE(0x004ab960, nfs::audio::RecordByte_4ab960);
NFS_DIAGNOSTIC_CODE(0x004ab960, nfs::audio::RecordByte_4ab960);
