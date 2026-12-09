#include "game/audio/speech/current_sound_ai.h"
#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "game/audio/speech/speech_eventhistory.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/speech/speech_target_state.h"
#include "game/nis/eaxcop.h"
#include "game/audio/effects/eaxdispatch.h"
#include "game/audio/original_data/objects.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::audio {
bool IsVehicleTypeOK_7050d0();
void* NFS_THISCALL GetRoadblock_704e00(void* self);
}  // namespace nfs::audio
namespace nfs::nis {
unsigned NFS_THISCALL Priority_707860(void* self);
}  // namespace nfs::nis



// Forty-four feeders of the sink at 0x00713B20, one storey above the plain
// forwarders held in nis/forward.cpp, dead/forward.cpp,
// dead/speechhelpers9.cpp, 10.cpp and 11.cpp and a few audio/ files.
// Each one is a virtual method of the class behind the two large tables
// at 0x008B1D98 and 0x008B21EC -- most of them sit in both, and several sit in
// the same table more than once -- and each does the same three things: it
// fills a record of one, two, three or four dwords on its own stack, hands the
// record to the sink together with two constant pointers and its own `this`,
// and returns. Nothing here loops, allocates or writes to the object.
//
// The sink takes five cdecl arguments -- byte count, record, descriptor, tag,
// owner -- copies the counted bytes out of the record with `rep movs`, keeps
// the descriptor, tag and owner beside them, and answers zero down every path
// it has. Two of the bodies below push a sixth dword the sink does not read;
// they are written the way the Sink6Fn forwarders (nis/forward.cpp and
// others) write their own, because that sixth slot is where the original's
// record pointer points.
//
// The return type is `unsigned` throughout, matching the two sibling files:
// where the original reaches the sink, eax is the sink's zero, and where it
// turns back early, eax is whatever the aborted path left -- the null global
// on most of them, a status word or the incoming eax on a few. The comments
// name the few that cannot be reproduced; none of those has a direct caller,
// only a table slot.

namespace nfs::nis {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

inline unsigned AsWord(const void* pointer) {
    return static_cast<unsigned>(reinterpret_cast<unsigned long>(pointer));
}

using Sink6Fn = unsigned(unsigned, const void*, unsigned, unsigned, void*,
                         unsigned);

inline unsigned Sink(unsigned size, const void* record, unsigned descriptor,
                     unsigned tag, void* owner) {
    return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        size, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(descriptor), static_cast<unsigned>(tag), reinterpret_cast<void*>(owner)));
}

inline unsigned Sink6(unsigned size, const void* record, unsigned descriptor,
                      unsigned tag, void* owner, unsigned extra) {
    return (static_cast<void>(extra), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        size, reinterpret_cast<const void*>(record),
        static_cast<unsigned>(descriptor), static_cast<unsigned>(tag), reinterpret_cast<void*>(owner))));
}

// The one global every body here reads, a pointer to the object the values are
// taken from. Some of the originals test it for null before dereferencing it
// and some do not; the difference is kept as it stands.
inline unsigned char* Context() {
    return *reinterpret_cast<unsigned char**>(NFS_ADDR(::nfs::audio::CurrentSoundAI()));
}

// The test eleven of these share: the counter at +0x104 against the signed byte
// at +0xB0 of the record at +0x184 and, only when the counter is the smaller of
// the two, the float at +0x140 against the one at +0x94 of that record.
//
// The float half is `fcomp` followed by `test ah,1`, which reads C0 on its own.
// C0 is set both when the left side is the smaller and when the two are
// unordered, so `>=` is the operator that carries both: it is false in each of
// those cases and true in no other. Written as `!(a < b)` the answer would come
// out the other way round for a NaN.
inline bool Ready(unsigned char* context) {
    unsigned char* record = At<unsigned char*>(context, 0x184);
    if (At<int>(context, 0x104) >= At<signed char>(record, 0xb0)) {
        return true;
    }
    return At<float>(context, 0x140) >= At<float>(record, 0x94);
}

// `mov eax,[ctx+0x54] / shr eax,0xb / test al,1`: bit eleven of the dword at
// +0x54, which eight of these hand over as one or two.
inline unsigned Bit11(unsigned char* context) {
    return ((At<unsigned>(context, 0x54) >> 11) & 1u) + 1u;
}

// The object at +0x130 with the signed word at +0x148 above one: the second
// half of the four bodies that report the value at 0x00901DA4.
inline unsigned SecondaryState(unsigned char* context) {
    if (At<void*>(context, 0x130) == nullptr) {
        return 1;
    }
    return At<short>(context, 0x148) > 1 ? 2u : 1u;
}

// Four functions of the original that are still the original's. The
// conventions are read off their own bodies: 0x00707860 and 0x00704E00 take
// `this` in ecx and return with a bare `ret`; 0x007050D0 reads no register it
// has not written and takes nothing at all; 0x004CB460 ends in `ret 0x4` and
// passes ecx through to 0x004CB3F0, which reads it as `this`, so the caller's
// `mov ecx,0x992718` is an argument and not a leftover.
inline unsigned Call_707860(void* self) {
    return ::nfs::Named<unsigned NFS_THISCALL(void*)>(&::nfs::nis::Priority_707860)(self);
}

inline bool Call_7050d0() {
    return ::nfs::Named<bool()>(&::nfs::audio::IsVehicleTypeOK_7050d0)();
}

inline void* Call_704e00(void* self) {
    return ::nfs::Named<void* NFS_THISCALL(void*)>(&::nfs::audio::GetRoadblock_704e00)(self);
}


}  // namespace

// Three dwords, the middle one a constant. The byte at +0x34 of the object
// decides the last: `setne` then `inc`, so it is two when the byte is set.
unsigned NFS_THISCALL Sink_716e80(void* self) {
    auto* const object = static_cast<::nfs::audio::SpeechTargetState*>(self);
    unsigned record[3];
    record[0] = object->eventTargetWord;
    record[1] = 1;
    record[2] = object->unk_34 != 0 ? 2u : 1u;
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Acknowledge)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Acknowledge>()), self);
}

// The same three dwords with the middle one taken from the shared test. Note
// the polarity: here it is `sete`, so a ready context gives one and a context
// that is not ready gives two -- the reverse of 0x00718CC0 below, which reaches
// the same test through `setne`.
unsigned NFS_THISCALL Sink_716ec0(void* self) {
    auto* const object = static_cast<::nfs::audio::SpeechTargetState*>(self);
    unsigned char* const context = Context();
    unsigned record[3];
    record[0] = object->eventTargetWord;
    record[2] = object->unk_34 != 0 ? 2u : 1u;
    record[1] = Ready(context) ? 1u : 2u;
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Acknowledge)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Acknowledge>()), self);
}

// One byte, and the byte is never written. `push ecx / push ecx` puts the
// owner in the fifth argument and allocates four more bytes the same way; the
// record pointer is the top end of those four, and nothing is ever stored
// there, so what goes over the wire is the high byte the push left behind --
// the high byte of `this`. The slot is passed as a sixth argument as well,
// the way the Sink6Fn forwarders (nis/forward.cpp and others) do it, because
// that is the slot the original's pointer points into.
unsigned NFS_THISCALL Sink_716f40(void* self) {
    unsigned slot = AsWord(self);
    return Sink6(0x1, reinterpret_cast<const unsigned char*>(&slot) + 3,
                 static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Interrupts_StaticInterrupt)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Interrupts_StaticInterrupt>()), self, slot);
}

// Two dwords, the second one the caller's argument. The global is tested first
// and nothing happens when it is null; eax is then the null itself.
unsigned NFS_THISCALL Sink_717050(void* self, unsigned value) {
    auto* const object = static_cast<::nfs::audio::SpeechTargetState*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = object->eventTargetWord;
    record[1] = value;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_HeatJump)), NFS_AT_INT(bss_00992384), self);
}

unsigned NFS_THISCALL Sink_717190(void* self) {
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = At<unsigned>(self, 0xc);
    record[1] = Bit11(context);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispPursEscGen)), NFS_AT_INT(bss_0099237C), self);
}

// Two arguments on the stack and only the second one read.
unsigned NFS_THISCALL Sink_7173e0(void* self, unsigned, unsigned value) {
    unsigned record[2];
    record[0] = At<unsigned>(self, 0xc);
    record[1] = value == 0 ? 2u : 1u;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Backup_DispBackupUpdate)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Backup_DispBackupUpdate>()), self);
}

unsigned NFS_THISCALL Sink_717820(void* self, unsigned value) {
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = At<unsigned>(self, 0xc);
    record[1] = value;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_DispJurisShift)), NFS_AT_INT(bss_009923BC), self);
}

// Three dwords behind two more tests. Both of the later exits leave the
// context pointer in eax rather than zero, and two callers of this one carry
// eax straight out through their own `ret`, so the pointer is returned.
unsigned NFS_THISCALL EAXDispatch_VehicleDescription(void* self) {
    auto* const eaxdispatch = static_cast<::nfs::audio::EAXDispatch*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[3];
    record[0] = eaxdispatch->field_c;
    unsigned char* const list = At<unsigned char*>(context, 0x230);
    if (list == nullptr) {
        return AsWord(context);
    }
    const unsigned count = At<unsigned>(list, 0x0);
    if (count == 0) {
        return AsWord(context);
    }
    record[1] = count;
    record[2] = At<unsigned>(At<unsigned char*>(context, 0x170), 0x40);
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_DispVehDescrip)), NFS_AT_INT(bss_00992354), self);
}

// The same body with the other pair of constants.
unsigned NFS_THISCALL Sink_717a40(void* self) {
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[3];
    record[0] = At<unsigned>(self, 0xc);
    unsigned char* const list = At<unsigned char*>(context, 0x230);
    if (list == nullptr) {
        return AsWord(context);
    }
    const unsigned count = At<unsigned>(list, 0x0);
    if (count == 0) {
        return AsWord(context);
    }
    record[1] = count;
    record[2] = At<unsigned>(At<unsigned char*>(context, 0x170), 0x40);
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_DispVehDescripVinyls)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Setup_DispVehDescripVinyls>()), self);
}

unsigned NFS_THISCALL Sink_717aa0(void* self) {
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = At<unsigned>(self, 0xc);
    record[1] = At<unsigned>(At<unsigned char*>(context, 0x170), 0x40);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_DispCustPaint)), NFS_AT_INT(bss_009923A4), self);
}

// The sink is reached whatever the global holds; only the second dword differs.
// The null branch and the clear-byte branch land on the same store, so eight is
// the value on both and one is the value on neither.
unsigned NFS_THISCALL Sink_717b70(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = 0x8;
    if (context != nullptr &&
        At<unsigned char>(At<unsigned char*>(context, 0x204), 0x59) != 0) {
        record[1] = 0x1;
    }
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliLostVisual)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliLostVisual>()), self);
}

// The second dword comes from a call the original makes on `this`.
unsigned NFS_THISCALL Sink_717bc0(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = Call_707860(self);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliIntentToBail)), NFS_AT_INT(bss_00992394), self);
}

unsigned NFS_THISCALL Sink_717c00(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = Call_707860(self);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliBailout)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliBailout>()), self);
}

// A single dword behind a gate the original opens with a call that takes no
// arguments. On the closed path eax is that call's own answer with only its low
// byte known to be zero, which is not reproduced: nothing calls this one
// directly, it is reached through a table slot.
unsigned NFS_THISCALL EAXAirSupport_BullhornArrest(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    if (!Call_7050d0()) {
        return 0;
    }
    unsigned record = cop->field_c;
    return Sink(0x4, &record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliBullhornArrest)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliBullhornArrest>()), self);
}

unsigned NFS_THISCALL Sink_717fc0(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = Bit11(context);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_Spotter)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Setup_Spotter>()), self);
}

unsigned NFS_THISCALL Sink_718010(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = Bit11(context);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_SpotterReply)), NFS_AT_INT(bss_0099232C), self);
}

unsigned NFS_THISCALL Sink_718340(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = Bit11(context);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_InitPursuit)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Setup_InitPursuit>()), self);
}

// Sixteen bytes go over, four of them written. The other twelve are whatever
// the stack held: the original reserves sixteen with `sub esp,0x10`, stores one
// dword into the first four and passes 0x10 as the count. The record is left
// the same size and the same three quarters of it uninitialised, because the
// count is what the instruction stream carries and shortening it would change
// what the sink copies.
unsigned NFS_THISCALL Sink_718790(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned record[4];
    record[0] = cop->field_c;
    return Sink(0x10, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Backup_NegativeBUReply)), NFS_AT_INT(bss_00992334), self);
}

// The caller's argument is read as a signed word. When it is not negative it
// goes over as it stands, sign-extended; when it is negative the shared test
// answers instead -- and here through `setne`, so a ready context gives two.
unsigned NFS_THISCALL Sink_718cc0(void* self, unsigned packed) {
    auto* const cop = static_cast<EAXCop*>(self);
    const short given = static_cast<short>(packed);
    unsigned record[2];
    if (given >= 0) {
        record[1] = static_cast<unsigned>(static_cast<int>(given));
    } else {
        record[1] = Ready(Context()) ? 2u : 1u;
    }
    record[0] = cop->field_c;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Outcome_OutcomeFail)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Outcome_OutcomeFail>()), self);
}

// Three dwords: the object's field, the low byte of the caller's argument, and
// the shared test. The global is dereferenced without being tested.
unsigned NFS_THISCALL Sink_718d50(void* self, unsigned flag) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[3];
    record[2] = Ready(context) ? 2u : 1u;
    record[0] = cop->field_c;
    record[1] = (flag & 0xffu) != 0 ? 2u : 1u;
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Outcome_StrategyReset)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Outcome_StrategyReset>()), self);
}

// The uninitialised byte again, with the other pair of constants.
unsigned NFS_THISCALL Sink_718dd0(void* self) {
    unsigned slot = AsWord(self);
    return Sink6(0x1, reinterpret_cast<const unsigned char*>(&slot) + 3,
                 static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReply)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReply>()), self, slot);
}

unsigned NFS_THISCALL EAXCop_Bullhorn(void* self) {
    auto* const eaxcop = static_cast<::nfs::nis::EAXCop*>(self);
    if (!Call_7050d0()) {
        return 0;
    }
    unsigned record = eaxcop->field_c;
    return Sink(0x4, &record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_Bullhorn)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Setup_Bullhorn>()), self);
}

// Both gates in front of the same two dwords.
unsigned NFS_THISCALL EAXCop_BullhornArrest(void* self) {
    auto* const eaxcop = static_cast<::nfs::nis::EAXCop*>(self);
    if (!Call_7050d0()) {
        return 0;
    }
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = eaxcop->field_c;
    record[1] = Ready(context) ? 2u : 1u;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Arrest_BullhornArrest)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Arrest_BullhornArrest>()), self);
}

unsigned NFS_THISCALL EAXCop_SuspectBehavior(void* self) {
    auto* const eaxcop = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = eaxcop->field_c;
    record[1] = Bit11(context);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectBehaviour)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectBehaviour>()), self);
}

unsigned NFS_THISCALL Sink_718f30(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = Bit11(context);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_SuspectConfirmed)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Setup_SuspectConfirmed>()), self);
}

// The shared test with no guard on the global at all.
unsigned NFS_THISCALL Sink_718f80(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = Ready(context) ? 2u : 1u;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectOutrun)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectOutrun>()), self);
}

unsigned NFS_THISCALL Sink_718ff0(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = Ready(context) ? 2u : 1u;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectUTurn)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectUTurn>()), self);
}

unsigned NFS_THISCALL Sink_719060(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = Ready(context) ? 2u : 1u;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_FocusChange)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_FocusChange>()), self);
}

// The widest of the four that report at 0x00901DA4. The second dword is one
// when the lookup at 0x004CB460 answers above zero or the shared test holds,
// and 0x40 otherwise -- the 0x40 is stored before the float comparison and left
// in place when C0 comes back set, which is why `>=` inside Ready is what
// carries the unordered case here as well. The lookup runs first, so the global
// is only touched when it answers zero or less.
unsigned NFS_THISCALL Sink_7190d0(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[3];
    record[0] = cop->field_c;
    record[1] = 0x1;
    if (::nfs::audio::SharedSpeechHistory().UseCount(0x62) <= 0 &&
        !Ready(context)) {
        record[1] = 0x40;
    }
    record[2] = SecondaryState(context);
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld>()), self);
}

unsigned NFS_THISCALL Sink_719170(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[3];
    record[0] = cop->field_c;
    record[1] = 0x8;
    record[2] = SecondaryState(context);
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld>()), self);
}

unsigned NFS_THISCALL Sink_7191d0(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[3];
    record[0] = cop->field_c;
    record[1] = 0x4;
    record[2] = SecondaryState(context);
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld>()), self);
}

unsigned NFS_THISCALL Sink_719230(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[3];
    record[0] = cop->field_c;
    record[1] = 0x2;
    record[2] = SecondaryState(context);
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld>()), self);
}

// The fifth of that group, and the one that reports nothing when the field at
// +0x1D4 is set. That exit leaves the context pointer in eax.
unsigned NFS_THISCALL Sink_719290(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (At<unsigned>(context, 0x1d4) != 0) {
        return AsWord(context);
    }
    unsigned record[3];
    record[0] = cop->field_c;
    record[1] = 0x10;
    record[2] = 0x1;
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollisionWorld>()), self);
}

// Three dwords: the object's field, the shared test, and the caller's argument
// as a flag. The global is dereferenced without being tested.
unsigned NFS_THISCALL Sink_719450(void* self, unsigned flag) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    unsigned record[3];
    record[2] = flag != 0 ? 2u : 1u;
    record[1] = Ready(context) ? 2u : 1u;
    record[0] = cop->field_c;
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_UnitDisabled)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_UnitDisabled>()), self);
}

// Five bodies that differ only in the constant they report. The gate is
// `fcomp` followed by `test ah,5` and `jnp`, which counts the set bits among C0
// and C2: one bit, and only one, means the float at +0x140 is below the one at
// +0x58 of the record and the two are ordered. That is plain `<`, which is
// false for a NaN exactly as the two set bits are even.
//
// On the closed path eax holds the status word over the high half of the
// context pointer, which is not reproduced: these are reached through table
// slots and nothing calls them directly.
unsigned NFS_THISCALL Sink_719500(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned char* const record_of = At<unsigned char*>(context, 0x184);
    if (!(At<float>(context, 0x140) < At<float>(record_of, 0x58))) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = 0x8;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout>()), self);
}

unsigned NFS_THISCALL Sink_719580(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned char* const record_of = At<unsigned char*>(context, 0x184);
    if (!(At<float>(context, 0x140) < At<float>(record_of, 0x58))) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = 0x1;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout>()), self);
}

unsigned NFS_THISCALL Sink_7195d0(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned char* const record_of = At<unsigned char*>(context, 0x184);
    if (!(At<float>(context, 0x140) < At<float>(record_of, 0x58))) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = 0x10;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout>()), self);
}

unsigned NFS_THISCALL Sink_719620(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned char* const record_of = At<unsigned char*>(context, 0x184);
    if (!(At<float>(context, 0x140) < At<float>(record_of, 0x58))) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = 0x4;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout>()), self);
}

unsigned NFS_THISCALL Sink_719670(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned char* const record_of = At<unsigned char*>(context, 0x184);
    if (!(At<float>(context, 0x140) < At<float>(record_of, 0x58))) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = 0x2;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Bailout>()), self);
}

unsigned NFS_THISCALL Sink_719720(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    if (Context() == nullptr) {
        return 0;
    }
    unsigned record = cop->field_c;
    return Sink(0x4, &record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::StaticRoadblock_CallForRB_sub)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::StaticRoadblock_CallForRB_sub>()), self);
}

// Two gates, the second of them a call on the context itself. When the global
// is null the original returns without touching eax at all, so what comes back
// is the caller's own; nothing calls this one directly, and zero is returned in
// its place.
unsigned NFS_THISCALL Sink_719830(void* self, unsigned flag) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    if (Call_704e00(context) == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = (flag & 0xffu) != 0 ? 2u : 1u;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBEngage)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBEngage>()), self);
}

unsigned NFS_THISCALL Sink_7198c0(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = Bit11(context);
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::StaticRoadblock_PursuitApproaching)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::StaticRoadblock_PursuitApproaching>()), self);
}

// The second dword is a field of the context and the same field is the gate.
unsigned NFS_THISCALL Sink_719a20(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned char* const context = Context();
    if (context == nullptr) {
        return 0;
    }
    const unsigned value = At<unsigned>(context, 0x1a4);
    if (value == 0) {
        return 0;
    }
    unsigned record[2];
    record[0] = cop->field_c;
    record[1] = value;
    return Sink(0x8, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_DirectionHigh)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DirectionHigh>()), self);
}

// Two arguments on the stack: the first goes over whole, the second as a flag
// read one byte wide.
unsigned NFS_THISCALL Sink_719ac0(void* self, unsigned value, unsigned flag) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned record[3];
    record[0] = cop->field_c;
    record[1] = value;
    record[2] = (flag & 0xffu) != 0 ? 2u : 1u;
    return Sink(0xc, record, static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_OffroadMoment)), static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_OffroadMoment>()), self);
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x00716e80, nfs::nis::Sink_716e80);
NFS_DIAGNOSTIC_CODE(0x00716e80, nfs::nis::Sink_716e80);
NFS_BIND_CODE(0x00716ec0, nfs::nis::Sink_716ec0);
NFS_DIAGNOSTIC_CODE(0x00716ec0, nfs::nis::Sink_716ec0);
NFS_BIND_CODE(0x00716f40, nfs::nis::Sink_716f40);
NFS_DIAGNOSTIC_CODE(0x00716f40, nfs::nis::Sink_716f40);
NFS_BIND_CODE(0x00717050, nfs::nis::Sink_717050);
NFS_DIAGNOSTIC_CODE(0x00717050, nfs::nis::Sink_717050);
NFS_BIND_CODE(0x00717190, nfs::nis::Sink_717190);
NFS_DIAGNOSTIC_CODE(0x00717190, nfs::nis::Sink_717190);
NFS_BIND_CODE(0x007173e0, nfs::nis::Sink_7173e0);
NFS_DIAGNOSTIC_CODE(0x007173e0, nfs::nis::Sink_7173e0);
NFS_BIND_CODE(0x00717820, nfs::nis::Sink_717820);
NFS_DIAGNOSTIC_CODE(0x00717820, nfs::nis::Sink_717820);
NFS_BIND_CODE(0x007179b0, nfs::nis::EAXDispatch_VehicleDescription);
NFS_DIAGNOSTIC_CODE(0x007179b0, nfs::nis::EAXDispatch_VehicleDescription);
NFS_BIND_CODE(0x00717a40, nfs::nis::Sink_717a40);
NFS_DIAGNOSTIC_CODE(0x00717a40, nfs::nis::Sink_717a40);
NFS_BIND_CODE(0x00717aa0, nfs::nis::Sink_717aa0);
NFS_DIAGNOSTIC_CODE(0x00717aa0, nfs::nis::Sink_717aa0);
NFS_BIND_CODE(0x00717b70, nfs::nis::Sink_717b70);
NFS_DIAGNOSTIC_CODE(0x00717b70, nfs::nis::Sink_717b70);
NFS_BIND_CODE(0x00717bc0, nfs::nis::Sink_717bc0);
NFS_DIAGNOSTIC_CODE(0x00717bc0, nfs::nis::Sink_717bc0);
NFS_BIND_CODE(0x00717c00, nfs::nis::Sink_717c00);
NFS_DIAGNOSTIC_CODE(0x00717c00, nfs::nis::Sink_717c00);
NFS_BIND_CODE(0x00717cd0, nfs::nis::EAXAirSupport_BullhornArrest);
NFS_DIAGNOSTIC_CODE(0x00717cd0, nfs::nis::EAXAirSupport_BullhornArrest);
NFS_BIND_CODE(0x00717fc0, nfs::nis::Sink_717fc0);
NFS_DIAGNOSTIC_CODE(0x00717fc0, nfs::nis::Sink_717fc0);
NFS_BIND_CODE(0x00718010, nfs::nis::Sink_718010);
NFS_DIAGNOSTIC_CODE(0x00718010, nfs::nis::Sink_718010);
NFS_BIND_CODE(0x00718340, nfs::nis::Sink_718340);
NFS_DIAGNOSTIC_CODE(0x00718340, nfs::nis::Sink_718340);
NFS_BIND_CODE(0x00718790, nfs::nis::Sink_718790);
NFS_DIAGNOSTIC_CODE(0x00718790, nfs::nis::Sink_718790);
NFS_BIND_CODE(0x00718cc0, nfs::nis::Sink_718cc0);
NFS_DIAGNOSTIC_CODE(0x00718cc0, nfs::nis::Sink_718cc0);
NFS_BIND_CODE(0x00718d50, nfs::nis::Sink_718d50);
NFS_DIAGNOSTIC_CODE(0x00718d50, nfs::nis::Sink_718d50);
NFS_BIND_CODE(0x00718dd0, nfs::nis::Sink_718dd0);
NFS_DIAGNOSTIC_CODE(0x00718dd0, nfs::nis::Sink_718dd0);
NFS_BIND_CODE(0x00718df0, nfs::nis::EAXCop_Bullhorn);
NFS_DIAGNOSTIC_CODE(0x00718df0, nfs::nis::EAXCop_Bullhorn);
NFS_BIND_CODE(0x00718e60, nfs::nis::EAXCop_BullhornArrest);
NFS_DIAGNOSTIC_CODE(0x00718e60, nfs::nis::EAXCop_BullhornArrest);
NFS_BIND_CODE(0x00718ee0, nfs::nis::EAXCop_SuspectBehavior);
NFS_DIAGNOSTIC_CODE(0x00718ee0, nfs::nis::EAXCop_SuspectBehavior);
NFS_BIND_CODE(0x00718f30, nfs::nis::Sink_718f30);
NFS_DIAGNOSTIC_CODE(0x00718f30, nfs::nis::Sink_718f30);
NFS_BIND_CODE(0x00718f80, nfs::nis::Sink_718f80);
NFS_DIAGNOSTIC_CODE(0x00718f80, nfs::nis::Sink_718f80);
NFS_BIND_CODE(0x00718ff0, nfs::nis::Sink_718ff0);
NFS_DIAGNOSTIC_CODE(0x00718ff0, nfs::nis::Sink_718ff0);
NFS_BIND_CODE(0x00719060, nfs::nis::Sink_719060);
NFS_DIAGNOSTIC_CODE(0x00719060, nfs::nis::Sink_719060);
NFS_BIND_CODE(0x007190d0, nfs::nis::Sink_7190d0);
NFS_DIAGNOSTIC_CODE(0x007190d0, nfs::nis::Sink_7190d0);
NFS_BIND_CODE(0x00719170, nfs::nis::Sink_719170);
NFS_DIAGNOSTIC_CODE(0x00719170, nfs::nis::Sink_719170);
NFS_BIND_CODE(0x007191d0, nfs::nis::Sink_7191d0);
NFS_DIAGNOSTIC_CODE(0x007191d0, nfs::nis::Sink_7191d0);
NFS_BIND_CODE(0x00719230, nfs::nis::Sink_719230);
NFS_DIAGNOSTIC_CODE(0x00719230, nfs::nis::Sink_719230);
NFS_BIND_CODE(0x00719290, nfs::nis::Sink_719290);
NFS_DIAGNOSTIC_CODE(0x00719290, nfs::nis::Sink_719290);
NFS_BIND_CODE(0x00719450, nfs::nis::Sink_719450);
NFS_DIAGNOSTIC_CODE(0x00719450, nfs::nis::Sink_719450);
NFS_BIND_CODE(0x00719500, nfs::nis::Sink_719500);
NFS_DIAGNOSTIC_CODE(0x00719500, nfs::nis::Sink_719500);
NFS_BIND_CODE(0x00719580, nfs::nis::Sink_719580);
NFS_DIAGNOSTIC_CODE(0x00719580, nfs::nis::Sink_719580);
NFS_BIND_CODE(0x007195d0, nfs::nis::Sink_7195d0);
NFS_DIAGNOSTIC_CODE(0x007195d0, nfs::nis::Sink_7195d0);
NFS_BIND_CODE(0x00719620, nfs::nis::Sink_719620);
NFS_DIAGNOSTIC_CODE(0x00719620, nfs::nis::Sink_719620);
NFS_BIND_CODE(0x00719670, nfs::nis::Sink_719670);
NFS_DIAGNOSTIC_CODE(0x00719670, nfs::nis::Sink_719670);
NFS_BIND_CODE(0x00719720, nfs::nis::Sink_719720);
NFS_DIAGNOSTIC_CODE(0x00719720, nfs::nis::Sink_719720);
NFS_BIND_CODE(0x00719830, nfs::nis::Sink_719830);
NFS_DIAGNOSTIC_CODE(0x00719830, nfs::nis::Sink_719830);
NFS_BIND_CODE(0x007198c0, nfs::nis::Sink_7198c0);
NFS_DIAGNOSTIC_CODE(0x007198c0, nfs::nis::Sink_7198c0);
NFS_BIND_CODE(0x00719a20, nfs::nis::Sink_719a20);
NFS_DIAGNOSTIC_CODE(0x00719a20, nfs::nis::Sink_719a20);
NFS_BIND_CODE(0x00719ac0, nfs::nis::Sink_719ac0);
NFS_DIAGNOSTIC_CODE(0x00719ac0, nfs::nis::Sink_719ac0);
