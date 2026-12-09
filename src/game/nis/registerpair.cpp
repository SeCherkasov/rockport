#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/nis/original_data/objects.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"
#include "game/nis/eaxcop.h"

namespace nfs::shape3 {

// Two words are laid out on the stack and their address is handed on with the
// name and the text beside it. The eight-byte area is cleaned by the caller,
// which is why the original adds 0x1c for five pushes.
template <unsigned Target, auto Name, auto Text>
unsigned NFS_THISCALL RegisterPair(void* self, unsigned value) {
    auto* const obj = static_cast<::nfs::nis::EAXCop*>(self);
    unsigned pair[2] = {obj->field_c, value};
    if constexpr (Target == 0x00713b20u) {
        return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        8u, reinterpret_cast<const void*>(pair),
        static_cast<unsigned>(Text.Address()), static_cast<unsigned>(Name.Address()), reinterpret_cast<void*>(self)));
    } else {
        return CodeAt<unsigned(unsigned, void*, unsigned, unsigned,
                               void*)>(Target)(8u, pair, Text.Address(), Name.Address(), self);
    }
}

// A name and a text are registered, with an uninitialised byte for the answer.
// The original leaves that byte alone too: `push ecx` only makes room for it.
template <unsigned Target, auto Name, auto Text, unsigned Kind,
          unsigned Extra>
unsigned RegisterFlag() {
    unsigned char slot;
    if constexpr (Target == 0x00713b20u) {
        return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        Kind, reinterpret_cast<const void*>(&slot),
        static_cast<unsigned>(Text.Address()), static_cast<unsigned>(Name.Address()), reinterpret_cast<void*>(Extra)));
    } else {
        return CodeAt<unsigned(unsigned, void*, unsigned, unsigned,
                               unsigned)>(Target)(Kind, &slot, Text.Address(), Name.Address(),
                                                  Extra);
    }
}

}  // namespace nfs::shape3

namespace nfs::audio {

void ScheduledSpeechEvent::ScheduleDDay(unsigned char payload) {
    Schedule(1u, &payload, ::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::D_Day), ::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::D_Day>(), nullptr);
}

void ScheduledSpeechEvent::ScheduleDispIntroRace(unsigned char payload) {
    Schedule(1u, &payload, ::nfs::audio::pursuit_speech::DescriptorAddress(::nfs::audio::pursuit_speech::Event::DispIntroRace), ::nfs::audio::pursuit_speech::ReceiverAddress<::nfs::audio::pursuit_speech::Event::DispIntroRace>(), nullptr);
}

}  // namespace nfs::audio

namespace {

NFS_BIND_CODE(0x00717b10, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSelfStrategy>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSelfStrategy>{}>);
NFS_DIAGNOSTIC_CODE(0x00717b10, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSelfStrategy>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSelfStrategy>{}>);
NFS_BIND_CODE(0x00717ca0, nfs::shape3::RegisterPair<0x713b20u, NFS_COPY_LOCATION(bss_0099235C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliHazardAlert>{}>);
NFS_DIAGNOSTIC_CODE(0x00717ca0, nfs::shape3::RegisterPair<0x713b20u, NFS_COPY_LOCATION(bss_0099235C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliHazardAlert>{}>);
NFS_BIND_CODE(0x00719360, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Civi>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Civi>{}>);
NFS_DIAGNOSTIC_CODE(0x00719360, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Civi>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Civi>{}>);
NFS_BIND_CODE(0x00719390, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Flip>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Flip>{}>);
NFS_DIAGNOSTIC_CODE(0x00719390, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Flip>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Flip>{}>);
NFS_BIND_CODE(0x007193c0, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Air>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Air>{}>);
NFS_DIAGNOSTIC_CODE(0x007193c0, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Air>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Air>{}>);
NFS_BIND_CODE(0x007193f0, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Spin>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Spin>{}>);
NFS_DIAGNOSTIC_CODE(0x007193f0, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Spin>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_CollWorld_Spin>{}>);
NFS_BIND_CODE(0x00719910, nfs::shape3::RegisterPair<0x713b20u, NFS_COPY_LOCATION(bss_0099234C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_HO>{}>);
NFS_DIAGNOSTIC_CODE(0x00719910, nfs::shape3::RegisterPair<0x713b20u, NFS_COPY_LOCATION(bss_0099234C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_HO>{}>);
NFS_BIND_CODE(0x00719940, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_TB>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_TB>{}>);
NFS_DIAGNOSTIC_CODE(0x00719940, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_TB>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_TB>{}>);
NFS_BIND_CODE(0x00719970, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_SS>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_SS>{}>);
NFS_DIAGNOSTIC_CODE(0x00719970, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_SS>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_SS>{}>);
NFS_BIND_CODE(0x007199a0, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_RE>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_RE>{}>);
NFS_DIAGNOSTIC_CODE(0x007199a0, nfs::shape3::RegisterPair<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_RE>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_InterruptRam_RE>{}>);
NFS_BIND_CODE(0x0071dba0, nfs::shape3::RegisterFlag<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReply>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReply>{}, 0x1u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0071dba0, nfs::shape3::RegisterFlag<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReply>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReply>{}, 0x1u, 0x0u>);
NFS_BIND_CODE(0x0071dbe0, nfs::shape3::RegisterFlag<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReplyFollow>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReplyFollow>{}, 0x1u, 0x0u>);
NFS_DIAGNOSTIC_CODE(0x0071dbe0, nfs::shape3::RegisterFlag<0x713b20u, ::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReplyFollow>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::ExtraCops_SwarmingReplyFollow>{}, 0x1u, 0x0u>);

}  // namespace
