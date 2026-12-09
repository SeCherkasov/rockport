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



// EmitPrimaryEngage, zSpeech.obj.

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
// 0x00717D70  "Setup_PrimaryEngage". thiscall, `ret 0x4`, answers a byte.
// The answer is a byte and only a byte: the original opens on `xor al,al` at
// 0x00717D79 and sets `mov al,0x1` at 0x00717DB0, never touching the rest of
// eax, so the declaration says `bool`.
// Three dwords -- and only the first of the three is ever written. The other
// two are eight bytes of the original's own frame that nothing in the body
// touches, so what goes over the wire there is whatever the stack held; they
// are cleared here, which is a value where the original had none.
//
// The report happens only on the falling edge: the argument zero and the
// counter at +0x38 still above zero. Slot +0x7C follows it, and the argument
// is stored into +0x38 down every path.
bool NFS_THISCALL EmitPrimaryEngage_717d70(void* self, int engaged) {
    auto* const cop = static_cast<::nfs::nis::EAXCop*>(self);
    bool answer = false;
    if (engaged == 0 && cop->field_38 > 0) {
        unsigned record[3] = {0, 0, 0};
        record[0] = cop->field_c;
        Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_PrimaryEngage)), NFS_AT_INT(bss_00992444), self);
        VSlot<void NFS_THISCALL(void*)>(self, 0x7c)(self);
        answer = true;
    }
    cop->field_38 = engaged;
    return answer;
}

}  // namespace nfs::sweepK

namespace nfs::sweepK {
// ---------------------------------------------------------------------------
// 0x007186E0  "Backup_BUArrives", slot 191, and
// 0x00718720  "Setup_PrimaryEngage", slot 204. thiscall, bare `ret`. Three
// dwords: the object's own word and slots +0x34 and +0x38 of the object
// itself.
namespace {
unsigned EmitOwnPair(void* self, unsigned descriptor, unsigned tag) {
    unsigned record[3];
    record[0] = static_cast<::nfs::nis::EAXCop*>(self)->field_c;
    record[1] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x34)(self);
    record[2] = VSlot<unsigned NFS_THISCALL(void*)>(self, 0x38)(self);
    return Sink(0xc, record, descriptor, tag, self);
}
}  // namespace

unsigned NFS_THISCALL EmitPrimaryEngage_718720(void* self) {
    return EmitOwnPair(self, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_PrimaryEngage)), NFS_AT_INT(bss_00992444));
}

}  // namespace nfs::sweepK

NFS_BIND_CODE(0x00717d70, nfs::sweepK::EmitPrimaryEngage_717d70);
NFS_DIAGNOSTIC_CODE(0x00717d70, nfs::sweepK::EmitPrimaryEngage_717d70);
NFS_BIND_CODE(0x00718720, nfs::sweepK::EmitPrimaryEngage_718720);
NFS_DIAGNOSTIC_CODE(0x00718720, nfs::sweepK::EmitPrimaryEngage_718720);
