#include "game/audio/speech/pursuit_speech_catalog.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



// EmitInitStrategy, zSpeech.obj.

namespace nfs::sweepK {
namespace {

// `mov eax,[obj] / call [eax+N]` with the object left in ecx: a real vtable,
// two dereferences deep, so the object goes in ecx and the slot is thiscall.
template <class Fn>
inline Fn* VSlot(void* object, unsigned offset) {
    unsigned char* const table = *reinterpret_cast<unsigned char**>(object);
    return *reinterpret_cast<Fn**>(table + offset);
}


inline unsigned Sink(unsigned size, const void* record, unsigned descriptor,
                     unsigned tag, void* owner) {
    return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        size, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(descriptor), static_cast<unsigned>(tag), reinterpret_cast<void*>(owner)));
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x007187C0  "RollingStrategy_InitStrategy". thiscall, `ret 0x4`, slot 170 of
// 0x008B1D98. Three dwords, and the switch on the argument less one is read
// out of the image at 0x00718830: 1->0x20, 2->4, 3->2, 6->0x10, and 4, 5 and
// everything outside 1..6 report nothing.
//
// Slot +0x78 is asked before the switch, so it is asked on the silent paths
// too; that is why it stands where it does here.
unsigned NFS_THISCALL EmitInitStrategy_7187c0(void* self, unsigned reason) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned record[3];
    record[1] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x78)(self);

    switch (reason) {
        case 1: record[2] = 0x20; break;
        case 2: record[2] = 4;    break;
        case 3: record[2] = 2;    break;
        case 6: record[2] = 0x10; break;
        default: return 0;
    }

    record[0] = cop->field_c;
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::RollingStrategy_InitStrategy)), NFS_AT_INT(bss_0099252C), self);
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x007187c0, nfs::sweepK::EmitInitStrategy_7187c0);
NFS_DIAGNOSTIC_CODE(0x007187c0, nfs::sweepK::EmitInitStrategy_7187c0);
