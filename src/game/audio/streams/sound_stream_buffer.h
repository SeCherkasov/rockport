#pragma once

#include <cstddef>

namespace nfs::audio {

struct SoundStreamBuffer {
    unsigned unk_00;
    unsigned unk_04;
    unsigned unk_08;
    void* buffer;
    unsigned bufferBytes;
    int handle;
    unsigned volume;

    int Create(unsigned first, unsigned second, unsigned extraBytes);
    int Open(unsigned first, unsigned second, void* storage,
             unsigned sizeWord, unsigned descriptionWord);
    void CloseStream();
    void Destroy();
    bool IsPlaying() const;
    int Stop();
    int Submit(int first, int second, int third);
    int Seek(int first, int second, int ignored, int fourth);
    int Restart(int first, int second);
    int SetAzimuth(int angle);
    int RampVolume(int value, int milliseconds);
    int SetVolume(int value, unsigned percentWord);
    unsigned Volume() const;
    int SetEffects(int first, int second);
    void* sub_004B2390(void* argument);
    void* sub_004B23C0(void* argument);
    void* sub_004B23F0(void* argument);
    void* sub_004B2420(void* argument);
    void* ReadStatus(void* output) const;
    int Buffered() const;
    int SetFlags0();
    int SetFlags1000();
    unsigned ReadState() const;
    int Position() const;
    int TimeRemaining() const;
    static int RequestStatus(int handle, int requestWord);

private:
    static void* AllocateStorage(unsigned size);
};
static_assert(sizeof(SoundStreamBuffer) == 0x1c);
static_assert(offsetof(SoundStreamBuffer, buffer) == 0x0c);
static_assert(offsetof(SoundStreamBuffer, bufferBytes) == 0x10);
static_assert(offsetof(SoundStreamBuffer, handle) == 0x14);
static_assert(offsetof(SoundStreamBuffer, volume) == 0x18);

}  // namespace nfs::audio
