#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/class_008a7590.h"
#include "core/original_data/shared/objects.h"

namespace nfs::b15 {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(reinterpret_cast<const char*>(self) +
                                       offset);
}

}  // namespace

}  // namespace nfs::b15

namespace nfs::audio {

// =========================================================== unknown ====

using nfs::b15::At;
using nfs::b15::Global;

// 0x006FF320. Is the argument the word at +0x8 of the object hanging off
// +0x88 of the singleton at 0x00992230? Answered in al alone.
unsigned char Speech_Manager_IsCopSpeechPlaying(unsigned value) {
    const void* const root = Global<const void*>(NFS_AT(bss_00992230));
    if (root == nullptr) {
        return 0u;
    }
    const void* const held = At<const void*>(root, 0x88);
    if (held == nullptr) {
        return 0u;
    }
    return At<unsigned>(held, 0x8) == value ? 1u : 0u;
}

// 0x006253D0. Vtable 0x008A7590, fixed size 0x10, one pointer and one byte.
void* NFS_THISCALL Construct_6253d0(void* self, void* payload,
                                    unsigned flag) {
    auto* const obj = static_cast<Class_008A7590*>(self);
    obj->field_4 = 0x10u;
    obj->field_0 = NFS_AT(rdata_008A7584, 0xc);
    obj->field_8 = payload;
    obj->field_c = static_cast<unsigned char>(flag);
    return self;
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x006ff320, nfs::audio::Speech_Manager_IsCopSpeechPlaying);
NFS_DIAGNOSTIC_CODE(0x006ff320, nfs::audio::Speech_Manager_IsCopSpeechPlaying);
NFS_BIND_CODE(0x006253d0, nfs::audio::Construct_6253d0);
NFS_DIAGNOSTIC_CODE(0x006253d0, nfs::audio::Construct_6253d0);
