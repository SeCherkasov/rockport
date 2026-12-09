#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/audio/original_data/objects.h"
#include "game/audio/speech/speech_module_slots.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
void NFS_THISCALL PublishByKind_6ff740(void* self, void* record, unsigned kind);
}  // namespace nfs::audio



// Speech::Manager, zSpeech.obj.

namespace nfs::audio {
namespace {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
struct SpeechModuleSlots {
    void* entries[2];
};
static_assert(sizeof(SpeechModuleSlots) == 8);
SpeechModuleSlots speechModuleSlots __asm__("speechModuleSlots") __attribute__((used)) {};

// Existing single-slot publishers still use these labels. Both labels now
// point into the same owned object, independent of input section order.
NFS_COPY_ALIAS(nisSpeechModuleSlot, speechModuleSlots, 0);
NFS_COPY_ALIAS(pursuitSpeechModuleSlot, speechModuleSlots, 4);
#endif

}  // namespace

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
void* ReadSpeechModuleSlot(int index) {
    if (static_cast<unsigned>(index) >= 2u) return nullptr;
    // The stream callback can replace either slot before the next read.
    return static_cast<void* volatile*>(speechModuleSlots.entries)[index];
}
#endif

// 0x007040A0, 31 bytes. Speech::Manager::AttachSFXOBJ: hand both words to
// the speech module of the index (table at 0x0099222C) when it is there
// (0x006FF740, thiscall, `ret 0x8`). cdecl, bare `ret`.
using Attach7040a0Fn = void NFS_THISCALL(void* self, void* object,
                                         unsigned value);

void AttachSfx_7040a0(int index, void* object, unsigned value) {
    void* const module = ReadSpeechModuleSlot(index);
    if (module != nullptr) {
        ::nfs::Named<Attach7040a0Fn>(&::nfs::audio::PublishByKind_6ff740)(module, object, value);
    }
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x007040a0, nfs::audio::AttachSfx_7040a0);
NFS_DIAGNOSTIC_CODE(0x007040a0, nfs::audio::AttachSfx_7040a0);
