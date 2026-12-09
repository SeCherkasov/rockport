#include "game/audio/streams/sound_stream_channel.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::audio {
int NFS_THISCALL CreateStream_4b2130(
    void* self, unsigned first, unsigned second, void* third,
    unsigned fourth, unsigned fifth) {
    return static_cast<SoundStreamBuffer*>(self)->Open(first, second, third, fourth, fifth);
}

bool NFS_THISCALL IsPlaying_4b21b0(void* self) {
    return static_cast<SoundStreamBuffer*>(self)->IsPlaying();
}

int NFS_THISCALL Status_4b2210(void* self) {
    return static_cast<SoundStreamBuffer*>(self)->Stop();
}

int NFS_THISCALL Forward_4b2230(void* self, int first, int second, int third) {
    return static_cast<SoundStreamBuffer*>(self)->Submit(first, second, third);
}

int NFS_THISCALL Forward_4b2250(
    void* self, int first, int second, int third, int fourth) {
    return static_cast<SoundStreamBuffer*>(self)->Seek(first, second, third, fourth);
}

int NFS_THISCALL SetAz_4b22a0(void* self, int angle) {
    return static_cast<SoundStreamBuffer*>(self)->SetAzimuth(angle);
}

int NFS_THISCALL RampVolume_4b22e0(void* self, int volume, int time) {
    return static_cast<SoundStreamBuffer*>(self)->RampVolume(volume, time);
}

unsigned NFS_THISCALL SndStrmWrapper_GetVol(void* self) {
    return static_cast<SoundStreamBuffer*>(self)->Volume();
}

int NFS_THISCALL SetFxLevel_4b2360(void* self, int first, int second) {
    return static_cast<SoundStreamBuffer*>(self)->SetEffects(first, second);
}

void* NFS_THISCALL StreamCall_4b2390(void* self, void* argument) {
    return static_cast<SoundStreamBuffer*>(self)->sub_004B2390(argument);
}

void* NFS_THISCALL StreamCall_4b23c0(void* self, void* argument) {
    return static_cast<SoundStreamBuffer*>(self)->sub_004B23C0(argument);
}

void* NFS_THISCALL StreamCall_4b23f0(void* self, void* argument) {
    return static_cast<SoundStreamBuffer*>(self)->sub_004B23F0(argument);
}

void* NFS_THISCALL StreamCall_4b2420(void* self, void* argument) {
    return static_cast<SoundStreamBuffer*>(self)->sub_004B2420(argument);
}

void* NFS_THISCALL StreamStatus_4b2450(void* self, void* output) {
    return static_cast<SoundStreamBuffer*>(self)->ReadStatus(output);
}

int NFS_THISCALL Buffered_4b24b0(void* self) {
    return static_cast<SoundStreamBuffer*>(self)->Buffered();
}

int NFS_THISCALL SetFlags_4b24f0(void* self) {
    return static_cast<SoundStreamBuffer*>(self)->SetFlags0();
}

int NFS_THISCALL SetFlags_4b2510(void* self) {
    return static_cast<SoundStreamBuffer*>(self)->SetFlags1000();
}

void NFS_THISCALL DestroyStream_4b2530(void* self) {
    static_cast<SoundStreamBuffer*>(self)->CloseStream();
}

int NFS_THISCALL Create_4baaf0(
    void* self, unsigned first, unsigned second, unsigned third) {
    return static_cast<SoundStreamBuffer*>(self)->Create(first, second, third);
}

unsigned NFS_THISCALL State_4baba0(void* self) {
    return static_cast<SoundStreamBuffer*>(self)->ReadState();
}

int NFS_THISCALL Position_4babd0(void* self) {
    return static_cast<SoundStreamBuffer*>(self)->Position();
}

int NFS_THISCALL SndStrmWrapper_GetTimeRemaining(void* self) {
    return static_cast<SoundStreamBuffer*>(self)->TimeRemaining();
}

int NFS_THISCALL Restart_4bace0(void* self, int first, int second) {
    return static_cast<SoundStreamBuffer*>(self)->Restart(first, second);
}

int NFS_THISCALL WritePercent_4bad20(void* self, int value, unsigned as_whole) {
    return static_cast<SoundStreamBuffer*>(self)->SetVolume(value, as_whole);
}

void NFS_THISCALL Close_4badc0(void* self) {
    static_cast<SoundStreamBuffer*>(self)->Destroy();
}

void NFS_THISCALL EAXS_StreamChannel_InitParams(void* self, int owner) {
    static_cast<SoundStreamChannel*>(self)->InitializeParams(reinterpret_cast<SoundStreamManager*>(owner));
}

void NFS_THISCALL StoreString_4b2020(void* self, const char* text, int tag) {
    static_cast<SoundStreamChannel*>(self)->StoreRequest(text, tag);
}

void NFS_THISCALL Push_4b2050(void* self) {
    static_cast<SoundStreamChannel*>(self)->PushRequest();
}

void NFS_THISCALL Clear_4b2080(void* self) {
    static_cast<SoundStreamChannel*>(self)->ClearRequests();
}

int NFS_THISCALL AddToStrmReq_4baa70(
    void* self, const char* name, unsigned second, unsigned third) {
    return static_cast<SoundStreamChannel*>(self)->AddRequest(name, second, third);
}

void* NFS_THISCALL ChannelStatus_4baac0(void* self, void* output) {
    return static_cast<SoundStreamChannel*>(self)->ReadStatus(output);
}

void NFS_THISCALL Destroy_4c4540(void* self) {
    static_cast<SoundStreamChannel*>(self)->Destroy();
}

int NFS_THISCALL Restart_4c45b0(void* self, const char* name, unsigned second) {
    return static_cast<SoundStreamChannel*>(self)->Restart(name, second);
}

int NFS_THISCALL InitChannel_4c4610(
    void* self, unsigned first, unsigned second, unsigned third, int slot) {
    return static_cast<SoundStreamChannel*>(self)->InitializeBuffer(first, second, third, slot);
}

void* NFS_THISCALL Construct_4c4500(void* self) {
    static_cast<SoundStreamChannel*>(self)->Initialize();
    return self;
}

int NFS_STDCALL RequestStatus_4b2480(int handle, int request) {
    return SoundStreamBuffer::RequestStatus(handle, request);
}
}  // namespace nfs::audio

NFS_BIND_CODE(0x004b2130, nfs::audio::CreateStream_4b2130);
NFS_DIAGNOSTIC_CODE(0x004b2130, nfs::audio::CreateStream_4b2130);
NFS_BIND_CODE(0x004b21b0, nfs::audio::IsPlaying_4b21b0);
NFS_DIAGNOSTIC_CODE(0x004b21b0, nfs::audio::IsPlaying_4b21b0);
NFS_BIND_CODE(0x004b2210, nfs::audio::Status_4b2210);
NFS_DIAGNOSTIC_CODE(0x004b2210, nfs::audio::Status_4b2210);
NFS_BIND_CODE(0x004b2230, nfs::audio::Forward_4b2230);
NFS_DIAGNOSTIC_CODE(0x004b2230, nfs::audio::Forward_4b2230);
NFS_BIND_CODE(0x004b2250, nfs::audio::Forward_4b2250);
NFS_DIAGNOSTIC_CODE(0x004b2250, nfs::audio::Forward_4b2250);
NFS_BIND_CODE(0x004b22a0, nfs::audio::SetAz_4b22a0);
NFS_DIAGNOSTIC_CODE(0x004b22a0, nfs::audio::SetAz_4b22a0);
NFS_BIND_CODE(0x004b22e0, nfs::audio::RampVolume_4b22e0);
NFS_DIAGNOSTIC_CODE(0x004b22e0, nfs::audio::RampVolume_4b22e0);
NFS_BIND_CODE(0x004b2350, nfs::audio::SndStrmWrapper_GetVol);
NFS_DIAGNOSTIC_CODE(0x004b2350, nfs::audio::SndStrmWrapper_GetVol);
NFS_BIND_CODE(0x004b2360, nfs::audio::SetFxLevel_4b2360);
NFS_DIAGNOSTIC_CODE(0x004b2360, nfs::audio::SetFxLevel_4b2360);
NFS_BIND_CODE(0x004b2390, nfs::audio::StreamCall_4b2390);
NFS_DIAGNOSTIC_CODE(0x004b2390, nfs::audio::StreamCall_4b2390);
NFS_BIND_CODE(0x004b23c0, nfs::audio::StreamCall_4b23c0);
NFS_DIAGNOSTIC_CODE(0x004b23c0, nfs::audio::StreamCall_4b23c0);
NFS_BIND_CODE(0x004b23f0, nfs::audio::StreamCall_4b23f0);
NFS_DIAGNOSTIC_CODE(0x004b23f0, nfs::audio::StreamCall_4b23f0);
NFS_BIND_CODE(0x004b2420, nfs::audio::StreamCall_4b2420);
NFS_DIAGNOSTIC_CODE(0x004b2420, nfs::audio::StreamCall_4b2420);
NFS_BIND_CODE(0x004b2450, nfs::audio::StreamStatus_4b2450);
NFS_DIAGNOSTIC_CODE(0x004b2450, nfs::audio::StreamStatus_4b2450);
NFS_BIND_CODE(0x004b24b0, nfs::audio::Buffered_4b24b0);
NFS_DIAGNOSTIC_CODE(0x004b24b0, nfs::audio::Buffered_4b24b0);
NFS_BIND_CODE(0x004b24f0, nfs::audio::SetFlags_4b24f0);
NFS_DIAGNOSTIC_CODE(0x004b24f0, nfs::audio::SetFlags_4b24f0);
NFS_BIND_CODE(0x004b2510, nfs::audio::SetFlags_4b2510);
NFS_DIAGNOSTIC_CODE(0x004b2510, nfs::audio::SetFlags_4b2510);
NFS_BIND_CODE(0x004b2530, nfs::audio::DestroyStream_4b2530);
NFS_DIAGNOSTIC_CODE(0x004b2530, nfs::audio::DestroyStream_4b2530);
NFS_BIND_CODE(0x004baaf0, nfs::audio::Create_4baaf0);
NFS_DIAGNOSTIC_CODE(0x004baaf0, nfs::audio::Create_4baaf0);
NFS_BIND_CODE(0x004baba0, nfs::audio::State_4baba0);
NFS_DIAGNOSTIC_CODE(0x004baba0, nfs::audio::State_4baba0);
NFS_BIND_CODE(0x004babd0, nfs::audio::Position_4babd0);
NFS_DIAGNOSTIC_CODE(0x004babd0, nfs::audio::Position_4babd0);
NFS_BIND_CODE(0x004bac20, nfs::audio::SndStrmWrapper_GetTimeRemaining);
NFS_DIAGNOSTIC_CODE(0x004bac20, nfs::audio::SndStrmWrapper_GetTimeRemaining);
NFS_BIND_CODE(0x004bace0, nfs::audio::Restart_4bace0);
NFS_DIAGNOSTIC_CODE(0x004bace0, nfs::audio::Restart_4bace0);
NFS_BIND_CODE(0x004bad20, nfs::audio::WritePercent_4bad20);
NFS_DIAGNOSTIC_CODE(0x004bad20, nfs::audio::WritePercent_4bad20);
NFS_BIND_CODE(0x004badc0, nfs::audio::Close_4badc0);
NFS_DIAGNOSTIC_CODE(0x004badc0, nfs::audio::Close_4badc0);
NFS_BIND_CODE(0x004b1f90, nfs::audio::EAXS_StreamChannel_InitParams);
NFS_DIAGNOSTIC_CODE(0x004b1f90, nfs::audio::EAXS_StreamChannel_InitParams);
NFS_BIND_CODE(0x004b2020, nfs::audio::StoreString_4b2020);
NFS_DIAGNOSTIC_CODE(0x004b2020, nfs::audio::StoreString_4b2020);
NFS_BIND_CODE(0x004b2050, nfs::audio::Push_4b2050);
NFS_DIAGNOSTIC_CODE(0x004b2050, nfs::audio::Push_4b2050);
NFS_BIND_CODE(0x004b2080, nfs::audio::Clear_4b2080);
NFS_DIAGNOSTIC_CODE(0x004b2080, nfs::audio::Clear_4b2080);
NFS_BIND_CODE(0x004baa70, nfs::audio::AddToStrmReq_4baa70);
NFS_DIAGNOSTIC_CODE(0x004baa70, nfs::audio::AddToStrmReq_4baa70);
NFS_BIND_CODE(0x004baac0, nfs::audio::ChannelStatus_4baac0);
NFS_DIAGNOSTIC_CODE(0x004baac0, nfs::audio::ChannelStatus_4baac0);
NFS_BIND_CODE(0x004c4540, nfs::audio::Destroy_4c4540);
NFS_DIAGNOSTIC_CODE(0x004c4540, nfs::audio::Destroy_4c4540);
NFS_BIND_CODE(0x004c45b0, nfs::audio::Restart_4c45b0);
NFS_DIAGNOSTIC_CODE(0x004c45b0, nfs::audio::Restart_4c45b0);
NFS_BIND_CODE(0x004c4610, nfs::audio::InitChannel_4c4610);
NFS_DIAGNOSTIC_CODE(0x004c4610, nfs::audio::InitChannel_4c4610);
NFS_BIND_CODE(0x004b2580, nfs::audio::Status_4b2210);
NFS_DIAGNOSTIC_CODE(0x004b2580, nfs::audio::Status_4b2210);
NFS_BIND_CODE(0x004c4500, nfs::audio::Construct_4c4500);
NFS_DIAGNOSTIC_CODE(0x004c4500, nfs::audio::Construct_4c4500);
NFS_BIND_CODE(0x004b2480, nfs::audio::RequestStatus_4b2480);
NFS_DIAGNOSTIC_CODE(0x004b2480, nfs::audio::RequestStatus_4b2480);
