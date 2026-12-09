#include "game/audio/speech/pursuit_speech_receivers.h"
#include "game/audio/speech/scheduled_speech_event.h"
#include "core/original_data/location.h"
#include "core/original_data/shared/objects.h"
#include "game/audio/original_data/objects.h"
#include "game/nis/original_data/objects.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/legacy/memory.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::nis {
}  // namespace nfs::nis



namespace nfs::shape4 {

namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// The same registration as RegisterPair, with a constant in place of the
// argument the caller would otherwise pass.
template <auto Name, auto Text, unsigned Value>
unsigned NFS_THISCALL RegisterPairConst(void* self) {
    unsigned pair[2] = {At<unsigned>(self, 0xc), Value};
    return reinterpret_cast<unsigned>(::nfs::audio::ScheduledSpeechEvent::Schedule(
        8u, reinterpret_cast<const void*>(pair),
        static_cast<unsigned>(Text.Address()), static_cast<unsigned>(Name.Address()), reinterpret_cast<void*>(self)));
}

}  // namespace nfs::shape4

namespace {

NFS_BIND_CODE(0x00716fc0, nfs::shape4::RegisterPairConst<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_Interrupt>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_Interrupt>{}, 0x1u>);
NFS_DIAGNOSTIC_CODE(0x00716fc0, nfs::shape4::RegisterPairConst<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_Interrupt>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_Interrupt>{}, 0x1u>);
NFS_BIND_CODE(0x00716ff0, nfs::shape4::RegisterPairConst<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_Interrupt>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_Interrupt>{}, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x00716ff0, nfs::shape4::RegisterPairConst<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::Interrupts_Interrupt>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::Interrupts_Interrupt>{}, 0x2u>);
NFS_BIND_CODE(0x00717020, nfs::shape4::RegisterPairConst<NFS_COPY_LOCATION(bss_0099231C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DriverHistory>{}, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x00717020, nfs::shape4::RegisterPairConst<NFS_COPY_LOCATION(bss_0099231C), ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::AnytimeEvents_DriverHistory>{}, 0x2u>);
NFS_BIND_CODE(0x00717b40, nfs::shape4::RegisterPairConst<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSelfStrategy>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSelfStrategy>{}, 0x2u>);
NFS_DIAGNOSTIC_CODE(0x00717b40, nfs::shape4::RegisterPairConst<::nfs::audio::pursuit_speech::ReceiverLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSelfStrategy>{}, ::nfs::audio::pursuit_speech::DescriptorLocation<::nfs::audio::pursuit_speech::Event::HeliSpecific_HeliSelfStrategy>{}, 0x2u>);

}  // namespace
