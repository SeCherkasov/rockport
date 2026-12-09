#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/audio/speech/speech_target_state.h"
#include "game/nis/eaxcop.h"
#include "game/audio/original_data/objects.h"
#include "game/nis/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



// Forward, zSpeech.obj.

namespace nfs::nis {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace


// 0x00716F60
unsigned NFS_THISCALL Forward_716f60(void* self) {
    unsigned value = static_cast<::nfs::audio::SpeechTargetState*>(self)->eventTargetWord;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam>())), reinterpret_cast<void*>(self))));
}
// 0x00716F90
unsigned NFS_THISCALL Forward_716f90(void* self) {
    unsigned value = static_cast<::nfs::audio::SpeechTargetState*>(self)->eventTargetWord;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRamHigh))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRamHigh>())), reinterpret_cast<void*>(self))));
}
// 0x00717110
unsigned NFS_THISCALL Forward_717110(void* self) {
    unsigned value = At<unsigned>(self, 0xc);
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Arrest_DispArrestReply))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Arrest_DispArrestReply>())), reinterpret_cast<void*>(self))));
}
// 0x00717C40
unsigned NFS_THISCALL Forward_717c40(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSwarming))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSwarming>())), reinterpret_cast<void*>(self))));
}
// 0x00717C70
unsigned NFS_THISCALL Forward_717c70(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSpotter))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSpotter>())), reinterpret_cast<void*>(self))));
}
// 0x00717D10
unsigned NFS_THISCALL Forward_717d10(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliQuadrentMoving))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliQuadrentMoving>())), reinterpret_cast<void*>(self))));
}
// 0x00717D40
unsigned NFS_THISCALL Forward_717d40(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliQuadrent))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliQuadrent>())), reinterpret_cast<void*>(self))));
}
// 0x00718060
unsigned NFS_THISCALL Forward_718060(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_Unit911Reply))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_Unit911Reply>())), reinterpret_cast<void*>(self))));
}
// 0x00718760
unsigned NFS_THISCALL Forward_718760(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Backup_UnitBUReply))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Backup_UnitBUReply>())), reinterpret_cast<void*>(self))));
}
// 0x00718AA0
unsigned NFS_THISCALL Forward_718aa0(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Outcome_AnticipateSuccess))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Outcome_AnticipateSuccess>())), reinterpret_cast<void*>(self))));
}
// 0x00718AD0
unsigned NFS_THISCALL Forward_718ad0(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Outcome_AnticipateFail))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Outcome_AnticipateFail>())), reinterpret_cast<void*>(self))));
}
// 0x00718E30
unsigned NFS_THISCALL Forward_718e30(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_BullhornPrefix))), static_cast<unsigned>(NFS_AT_INT(bss_009923C4)), reinterpret_cast<void*>(self))));
}
// 0x00719420
unsigned NFS_THISCALL Forward_719420(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectBrake))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_SuspectBrake>())), reinterpret_cast<void*>(self))));
}
// 0x007194D0
unsigned NFS_THISCALL Forward_7194d0(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_PursuitUpdateRep))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_PursuitUpdateRep>())), reinterpret_cast<void*>(self))));
}
// 0x00719550
unsigned NFS_THISCALL Forward_719550(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_BailoutDeny))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::AnytimeEvents_BailoutDeny>())), reinterpret_cast<void*>(self))));
}
// 0x00719890
unsigned NFS_THISCALL Forward_719890(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBAverted))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::StaticRoadblock_RBAverted>())), reinterpret_cast<void*>(self))));
}
// 0x00719A60
unsigned NFS_THISCALL Forward_719a60(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Backup_CallForSwarming))), static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::Backup_CallForSwarming>())), reinterpret_cast<void*>(self))));
}
// 0x00719A90
unsigned NFS_THISCALL Forward_719a90(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::Setup_SpotterWanted))), static_cast<unsigned>(NFS_AT_INT(bss_00992314)), reinterpret_cast<void*>(self))));
}
// 0x00719B00
unsigned NFS_THISCALL Forward_719b00(void* self) {
    auto* const cop = static_cast<EAXCop*>(self);
    unsigned value = cop->field_c;
    return (static_cast<void>(value), reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        0x4, reinterpret_cast<const void*>(&value),
        static_cast<unsigned>(static_cast<int>(::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::AnytimeEvents_WeatherReport))), static_cast<unsigned>(NFS_AT_INT(bss_0099236C)), reinterpret_cast<void*>(self))));
}

}  // namespace nfs::nis

NFS_BIND_CODE(0x00716f60, nfs::nis::Forward_716f60);
NFS_DIAGNOSTIC_CODE(0x00716f60, nfs::nis::Forward_716f60);
NFS_BIND_CODE(0x00716f90, nfs::nis::Forward_716f90);
NFS_DIAGNOSTIC_CODE(0x00716f90, nfs::nis::Forward_716f90);
NFS_BIND_CODE(0x00717110, nfs::nis::Forward_717110);
NFS_DIAGNOSTIC_CODE(0x00717110, nfs::nis::Forward_717110);
NFS_BIND_CODE(0x00717c40, nfs::nis::Forward_717c40);
NFS_DIAGNOSTIC_CODE(0x00717c40, nfs::nis::Forward_717c40);
NFS_BIND_CODE(0x00717c70, nfs::nis::Forward_717c70);
NFS_DIAGNOSTIC_CODE(0x00717c70, nfs::nis::Forward_717c70);
NFS_BIND_CODE(0x00717d10, nfs::nis::Forward_717d10);
NFS_DIAGNOSTIC_CODE(0x00717d10, nfs::nis::Forward_717d10);
NFS_BIND_CODE(0x00717d40, nfs::nis::Forward_717d40);
NFS_DIAGNOSTIC_CODE(0x00717d40, nfs::nis::Forward_717d40);
NFS_BIND_CODE(0x00718060, nfs::nis::Forward_718060);
NFS_DIAGNOSTIC_CODE(0x00718060, nfs::nis::Forward_718060);
NFS_BIND_CODE(0x00718760, nfs::nis::Forward_718760);
NFS_DIAGNOSTIC_CODE(0x00718760, nfs::nis::Forward_718760);
NFS_BIND_CODE(0x00718aa0, nfs::nis::Forward_718aa0);
NFS_DIAGNOSTIC_CODE(0x00718aa0, nfs::nis::Forward_718aa0);
NFS_BIND_CODE(0x00718ad0, nfs::nis::Forward_718ad0);
NFS_DIAGNOSTIC_CODE(0x00718ad0, nfs::nis::Forward_718ad0);
NFS_BIND_CODE(0x00718e30, nfs::nis::Forward_718e30);
NFS_DIAGNOSTIC_CODE(0x00718e30, nfs::nis::Forward_718e30);
NFS_BIND_CODE(0x00719420, nfs::nis::Forward_719420);
NFS_DIAGNOSTIC_CODE(0x00719420, nfs::nis::Forward_719420);
NFS_BIND_CODE(0x007194d0, nfs::nis::Forward_7194d0);
NFS_DIAGNOSTIC_CODE(0x007194d0, nfs::nis::Forward_7194d0);
NFS_BIND_CODE(0x00719550, nfs::nis::Forward_719550);
NFS_DIAGNOSTIC_CODE(0x00719550, nfs::nis::Forward_719550);
NFS_BIND_CODE(0x00719890, nfs::nis::Forward_719890);
NFS_DIAGNOSTIC_CODE(0x00719890, nfs::nis::Forward_719890);
NFS_BIND_CODE(0x00719a60, nfs::nis::Forward_719a60);
NFS_DIAGNOSTIC_CODE(0x00719a60, nfs::nis::Forward_719a60);
NFS_BIND_CODE(0x00719a90, nfs::nis::Forward_719a90);
NFS_DIAGNOSTIC_CODE(0x00719a90, nfs::nis::Forward_719a90);
NFS_BIND_CODE(0x00719b00, nfs::nis::Forward_719b00);
NFS_DIAGNOSTIC_CODE(0x00719b00, nfs::nis::Forward_719b00);
