#include "core/hook.h"
#include "core/original.h"
#include "game/audio/legacy/class_008b1d20.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Small readers of the speech module: a name with the empty-string
// fallback, and the idle word at 0x00992264 (audio/updateentryreading.cpp
// writes it, audio/pursuitspeech.cpp reads it).

namespace nfs::audio {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

__attribute__((naked, noipa)) unsigned char NFS_THISCALL SpeechModuleDefaultSlot10(const Class_008B1D20*, unsigned, unsigned, unsigned) {
    asm volatile("xorb %%al, %%al\n\tret $12" ::: "eax", "cc");
}

// 0x006FF6A0, 13 bytes. Slot 9 of 0x008B1D20 (also 0x008B21EC[24] and
// 0x008B24A8[27]): the text at +0x3C, or the empty string at 0x00890978
// when there is none. thiscall, no stack words, `ret`.
const char* NFS_THISCALL GetName_6ff6a0(void* self) {
    auto* const object = static_cast<Class_008B1D20*>(self);
    const char* const name = object->field_3c;
    if (name != nullptr) {
        return name;
    }
    return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
}

// 0x006FEDC0, 7 bytes. The sixteen-bit word at 0x00992264 (`mov ax`).
// cdecl, no arguments, `ret`.
unsigned short GetIdleWord_6fedc0() {
    return Global<unsigned short>(NFS_AT(bss_00992264));
}


__attribute__((noipa))
int NFS_THISCALL ReadSpeechModuleWord24(const Class_008B1D20* source) {
    static_assert(offsetof(Class_008B1D20, field_24) == 0x24);
    return source->field_24;
}

// The module tables use an AL-only reply; the upper EAX bits are preserved.
__attribute__((naked, noipa))
unsigned char NFS_THISCALL ReadSpeechModuleByte50(const Class_008B1D20*) {
    static_assert(offsetof(Class_008B1D20, field_50) == 0x50);
    asm volatile("movb %c0(%%ecx),%%al\n\tret"
                 :: "i"(offsetof(Class_008B1D20, field_50)) : "eax", "memory");
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x006ff6a0, nfs::audio::GetName_6ff6a0);
NFS_DIAGNOSTIC_CODE(0x006ff6a0, nfs::audio::GetName_6ff6a0);
NFS_BIND_CODE(0x006fedc0, nfs::audio::GetIdleWord_6fedc0);
NFS_DIAGNOSTIC_CODE(0x006fedc0, nfs::audio::GetIdleWord_6fedc0);

NFS_BIND_CODE(0x006ff690, nfs::audio::ReadSpeechModuleWord24);
NFS_DIAGNOSTIC_CODE(0x006ff690, nfs::audio::ReadSpeechModuleWord24);

NFS_BIND_CODE(0x006ff6b0, nfs::audio::SpeechModuleDefaultSlot10);
NFS_DIAGNOSTIC_CODE(0x006ff6b0, nfs::audio::SpeechModuleDefaultSlot10);
NFS_BIND_CODE(0x006ff6c0, nfs::audio::ReadSpeechModuleByte50);
NFS_DIAGNOSTIC_CODE(0x006ff6c0, nfs::audio::ReadSpeechModuleByte50);
