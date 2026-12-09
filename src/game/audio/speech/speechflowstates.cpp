#include "game/audio/speech/current_sound_ai.h"
#include "core/hook.h"
#include "game/audio/legacy/class_008b1f28.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
}  // namespace nfs::audio



// Speech flows switching state. Every flow table has
// Speech::SpeechFlow::ChangeStateTo in slot 3 (0x00700680 in the base
// tables, 0x00704C00 in 0x008B1F4C: thiscall, the new state, `ret 4`); the
// mode of the speech manager is the word at +0x1D4 of the object whose
// pointer is at 0x00993CC8.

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

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(object), offset);
}

using ChangeStateFn = void NFS_THISCALL(void* self, int state);

int ManagerMode() {
    return At<int>(Global<void*>(NFS_ADDR(::nfs::audio::CurrentSoundAI())), 0x1d4);
}

}  // namespace

// 0x00700D70, 13 bytes. Event handler registered by the constructor
// 0x0070D880 (thiscall, the message, `ret 4`): the message word is
// overwritten with 999 (0x3E7) and the flow's slot 3 is tail-jumped to, so
// ChangeStateTo(999). thiscall, one stack word, `ret 4` (the callee's).
void NFS_THISCALL OnEvent_700d70(void* self, const void* message) {
    (void)message;
    Slot<ChangeStateFn>(self, 0xc)(self, 0x3e7);
}

// 0x00700D80, 8 bytes. Event handler registered by 0x0070D880: slot 5 of
// the flow (0x00700F00 in 0x008B1F4C: thiscall, no stack words, bare
// `ret`), the message not looked at. thiscall, one stack word, `ret 4`.
using Reset700d80Fn = void NFS_THISCALL(void* self);

void NFS_THISCALL OnEvent_700d80(void* self, const void* message) {
    (void)message;
    Slot<Reset700d80Fn>(self, 0x14)(self);
}



// 0x00704880, 28 bytes. ChangeStateTo(1) when the manager's mode is 0 or
// 1. Entry 0 of the table at 0x008B1F04. thiscall, no stack words, `ret`.
void NFS_THISCALL Enter_704880(void* self) {
    const int mode = ManagerMode();
    if (mode == 0 || mode == 1) {
        Slot<ChangeStateFn>(self, 0xc)(self, 1);
    }
}

// 0x007048A0, 25 bytes. ChangeStateTo(999) unless the manager's mode is 2.
// Entry 6 of the table at 0x008B1F04. thiscall, no stack words, `ret`.
void NFS_THISCALL Leave_7048a0(void* self) {
    if (ManagerMode() != 2) {
        Slot<ChangeStateFn>(self, 0xc)(self, 0x3e7);
    }
}

// 0x007200B0, 16 bytes. Slot 1 of the flow table 0x008B1F28: 0x0071ED00,
// then a tail jump to 0x0071F410, both thiscall on this with no stack
// words. thiscall, no stack words, `ret`.
void NFS_THISCALL Update_7200b0(void* self) {
    Class_008B1F28::Watch(static_cast<Class_008B1F28*>(self));
    Class_008B1F28::Update(static_cast<Class_008B1F28*>(self));
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00700d70, nfs::audio::OnEvent_700d70);
NFS_DIAGNOSTIC_CODE(0x00700d70, nfs::audio::OnEvent_700d70);
NFS_BIND_CODE(0x00700d80, nfs::audio::OnEvent_700d80);
NFS_DIAGNOSTIC_CODE(0x00700d80, nfs::audio::OnEvent_700d80);
NFS_BIND_CODE(0x00704880, nfs::audio::Enter_704880);
NFS_DIAGNOSTIC_CODE(0x00704880, nfs::audio::Enter_704880);
NFS_BIND_CODE(0x007048a0, nfs::audio::Leave_7048a0);
NFS_DIAGNOSTIC_CODE(0x007048a0, nfs::audio::Leave_7048a0);
NFS_BIND_CODE(0x007200b0, nfs::audio::Update_7200b0);
NFS_DIAGNOSTIC_CODE(0x007200b0, nfs::audio::Update_7200b0);
