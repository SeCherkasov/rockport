#include <cstring>

#include "game/sim/legacy/class_008b08ac.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sim {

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

namespace {

void* Offset(void* base, int delta) {
    return static_cast<unsigned char*>(base) + delta;
}

// The original moves these words with `mov` pairs; the fields are floats
// elsewhere, so the copy goes through memcpy and never reads them as one.
void CopyWord(void* to, const void* from) {
    std::memcpy(to, from, 4u);
}

}  // namespace

// 0x006EEB70, 149 bytes. A slot of five tables; `self` is the subobject at
// +0x0C. thiscall, `ret 0x8`, the first word unused; always answers one.
// It fills the record `out`: +0x50 from slot +0x0C, +0x54 from -0x04, the
// fourth and third rows of the matrix from slot +0x3C at +0x00 and +0x10,
// slots +0x34 and +0x38 write +0x20 and +0x30, and +0x48 takes +0x08 of the
// link at +0x1C when there is one.
bool NFS_THISCALL Class_008B08AC::FillRecord(void* self, unsigned, void* out) {
    auto* const obj = static_cast<nfs::sim::Class_008B08AC*>(self);
    void* const object = Offset(self, -0xc);
    using WordFn = unsigned NFS_THISCALL(void* self);
    using FillFn = void NFS_THISCALL(void* self, void* out);
    At<unsigned>(out, 0x50) = Slot<WordFn>(object, 0xc)(object);
    CopyWord(Offset(out, 0x54), Offset(self, -0x4));
    unsigned char matrix[0x40];
    Slot<FillFn>(object, 0x3c)(object, matrix);
    for (int i = 0; i < 16; i += 4) {
        CopyWord(Offset(out, i), matrix + 0x30 + i);
    }
    for (int i = 0; i < 16; i += 4) {
        CopyWord(Offset(out, 0x10 + i), matrix + 0x20 + i);
    }
    Slot<FillFn>(object, 0x34)(object, Offset(out, 0x20));
    Slot<FillFn>(object, 0x38)(object, Offset(out, 0x30));
    void* const link = obj->field_1c;
    if (link != nullptr) {
        CopyWord(Offset(out, 0x48), Offset(link, 0x8));
    }
    return true;
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006eeb70, nfs::sim::Class_008B08AC::FillRecord);
NFS_DIAGNOSTIC_CODE(0x006eeb70, nfs::sim::Class_008B08AC::FillRecord);
