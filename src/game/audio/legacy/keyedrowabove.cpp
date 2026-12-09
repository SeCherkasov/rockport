#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/channels/described_field_decoder.h"
#include "game/audio/legacy/class_00895d58.h"




// FindAbove, zEAXSound.obj.

// zEAXSound.obj: the first keyed row past a threshold that a matcher takes.

namespace nfs::audio {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// Slot 0x00 of the matcher: thiscall, one stack word, answer in al.
using Match49e190Fn = bool NFS_THISCALL(void* self, void* fields);

}  // namespace

// 0x0049E190, 149 bytes. vtable_00895C98[61]. The definition at +0x0C holds
// the row count (word at +0x06), a byte at +0x08 whose low bit picks the
// row base (+0x0A or +0x0C past twice that byte) and the row stride (byte at
// +0x09). Each row's leading float key is loaded and kept by the `fst` into
// the matcher's argument slot; rows whose key is below or equal to the
// threshold are passed over (`test ah,0x41` / `jnp`, so a NaN key is
// looked at). A looked-at row is unpacked into a 0x50-byte frame buffer
// (0x0049DEF0, row + 4) and offered to the matcher's slot 0x00; the first
// yes writes the kept key to `out` and answers 1. The count is re-read each
// round (signed `jl`). No match answers 0. thiscall, three stack words,
// `ret 0xc`.
bool NFS_THISCALL FindAbove_49e190(void* self, void* matcher,
                                   float threshold, float* out) {
    auto* const obj = static_cast<Class_00895D58*>(self);
    void* const definition = obj->field_c;
    if (At<unsigned short>(definition, 0x6) == 0) {
        return false;
    }
    int index = 0;
    do {
        const unsigned char layout = At<unsigned char>(definition, 0x8);
        unsigned char* const base =
            static_cast<unsigned char*>(definition) + layout * 2u +
            ((layout & 1u) != 0 ? 0xau : 0xcu);
        unsigned char* const row =
            base + At<unsigned char>(definition, 0x9) *
                       static_cast<unsigned>(index);
        const long double key = At<float>(row, 0x0);
        volatile float kept = key;
        if (!(key <= threshold)) {
            unsigned char fields[0x50];
            ::nfs::anim::DescribedFieldDecoder::Unpack(self, row + 4, fields);
            void* const table = At<void*>(matcher, 0x0);
            if (At<Match49e190Fn*>(table, 0x0)(matcher, fields)) {
                *out = kept;
                return true;
            }
        }
        ++index;
    } while (index < static_cast<int>(At<unsigned short>(definition, 0x6)));
    return false;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x0049e190, nfs::audio::FindAbove_49e190);
NFS_DIAGNOSTIC_CODE(0x0049e190, nfs::audio::FindAbove_49e190);
